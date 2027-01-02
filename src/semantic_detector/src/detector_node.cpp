// YOLOv8n TensorRT 语义检测节点.
// 输入: sensor_msgs/msg/Image; 输出: vision_msgs/msg/Detection2DArray 与带框标注图像传感器消息.
// 预处理: letterbox 到 640x640 -> RGB -> 归一化 x / 255 -> NCHW.
// 输出张量 output0 形状 1x84x8400, 前 4 维为框中心与宽高, 后 80 维为类别分数.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <NvInfer.h>
#include <cuda_runtime_api.h>
#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/imgproc.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>

namespace {

constexpr int kInputWidth = 640;
constexpr int kInputHeight = 640;
constexpr int kNumClasses = 80;
constexpr int kNumChannels = 4 + kNumClasses;
constexpr int kNumAnchors = 8400;
constexpr float kLetterboxFill = 114.0F / 255.0F;

class TrtLogger : public nvinfer1::ILogger {
  public:
    void log(Severity severity, const char* msg) noexcept override {
        if (severity <= Severity::kWARNING) {
            RCLCPP_WARN(rclcpp::get_logger("semantic_detector"), "[TRT] %s", msg);
        }
    }
};

void checkCuda(cudaError_t error, const char* what) {
    if (error != cudaSuccess) {
        throw std::runtime_error(std::string(what) + ": " + cudaGetErrorString(error));
    }
}

std::vector<char> readBinaryFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("failed to open engine: " + path);
    }
    const std::streamsize size = file.tellg();
    if (size <= 0) {
        throw std::runtime_error("empty engine: " + path);
    }
    file.seekg(0, std::ios::beg);
    std::vector<char> data(static_cast<size_t>(size));
    if (!file.read(data.data(), size)) {
        throw std::runtime_error("failed to read engine: " + path);
    }
    return data;
}

struct Candidate {
    float cx;
    float cy;
    float w;
    float h;
    float score;
    int class_id;
};

float iou(const Candidate& a, const Candidate& b) {
    const float ax1 = a.cx - a.w * 0.5F;
    const float ay1 = a.cy - a.h * 0.5F;
    const float ax2 = a.cx + a.w * 0.5F;
    const float ay2 = a.cy + a.h * 0.5F;
    const float bx1 = b.cx - b.w * 0.5F;
    const float by1 = b.cy - b.h * 0.5F;
    const float bx2 = b.cx + b.w * 0.5F;
    const float by2 = b.cy + b.h * 0.5F;
    const float inter_w = std::max(0.0F, std::min(ax2, bx2) - std::max(ax1, bx1));
    const float inter_h = std::max(0.0F, std::min(ay2, by2) - std::max(ay1, by1));
    const float inter = inter_w * inter_h;
    const float union_area = a.w * a.h + b.w * b.h - inter;
    return union_area > 0.0F ? inter / union_area : 0.0F;
}

class DetectorNode : public rclcpp::Node {
  public:
    DetectorNode() : Node("detector_node"), logger_() {
        engine_path_ = declare_parameter<std::string>("engine_path", "models/yolov8n.engine");
        input_topic_ =
            declare_parameter<std::string>("input_topic", "/camera/camera/color/image_raw");
        output_topic_ =
            declare_parameter<std::string>("output_topic", "/semantic_detector/detections");
        annotated_topic_ =
            declare_parameter<std::string>("annotated_topic", "/semantic_detector/annotated_image");
        confidence_threshold_ =
            static_cast<float>(declare_parameter<double>("confidence_threshold", 0.25));
        nms_iou_threshold_ =
            static_cast<float>(declare_parameter<double>("nms_iou_threshold", 0.45));
        max_detections_ = declare_parameter<int>("max_detections", 100);

        loadEngine();

        publisher_ = create_publisher<vision_msgs::msg::Detection2DArray>(output_topic_, 10);
        if (!annotated_topic_.empty()) {
            annotated_publisher_ = create_publisher<sensor_msgs::msg::Image>(annotated_topic_, 10);
        }
        subscription_ = create_subscription<sensor_msgs::msg::Image>(
            input_topic_,
            10,
            std::bind(&DetectorNode::imageCallback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(
            get_logger(),
            "YOLO TensorRT node started: engine=%s input=%s output=%s annotated=%s",
            engine_path_.c_str(),
            input_topic_.c_str(),
            output_topic_.c_str(),
            annotated_topic_.empty() ? "disabled" : annotated_topic_.c_str()
        );
    }

    ~DetectorNode() override {
        if (input_device_ != nullptr) {
            cudaFree(input_device_);
        }
        if (output_device_ != nullptr) {
            cudaFree(output_device_);
        }
        if (stream_ != nullptr) {
            cudaStreamDestroy(stream_);
        }
        delete context_;
        delete engine_;
        delete runtime_;
    }

  private:
    void loadEngine() {
        const std::vector<char> engine_data = readBinaryFile(engine_path_);
        runtime_ = nvinfer1::createInferRuntime(logger_);
        if (runtime_ == nullptr) {
            throw std::runtime_error("createInferRuntime failed");
        }
        engine_ = runtime_->deserializeCudaEngine(engine_data.data(), engine_data.size());
        if (engine_ == nullptr) {
            throw std::runtime_error("deserializeCudaEngine failed");
        }
        context_ = engine_->createExecutionContext();
        if (context_ == nullptr) {
            throw std::runtime_error("createExecutionContext failed");
        }
        input_index_ = engine_->getBindingIndex("images");
        output_index_ = engine_->getBindingIndex("output0");
        if (input_index_ < 0 || output_index_ < 0) {
            throw std::runtime_error("engine bindings images/output0 not found");
        }

        const size_t input_bytes =
            static_cast<size_t>(kInputWidth) * kInputHeight * 3 * sizeof(float);
        const size_t output_bytes = static_cast<size_t>(kNumChannels) * kNumAnchors * sizeof(float);
        checkCuda(cudaMalloc(&input_device_, input_bytes), "cudaMalloc input");
        checkCuda(cudaMalloc(&output_device_, output_bytes), "cudaMalloc output");
        checkCuda(cudaStreamCreate(&stream_), "cudaStreamCreate");
        RCLCPP_INFO(
            get_logger(),
            "Engine loaded: images=1x3x%dx%d output0=1x%dx%d",
            kInputWidth,
            kInputHeight,
            kNumChannels,
            kNumAnchors
        );
    }

    void imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr msg) {
        try {
            const auto cv_image = cv_bridge::toCvCopy(msg, "rgb8");
            const cv::Mat& image = cv_image->image;
            const float scale = std::min(
                static_cast<float>(kInputWidth) / image.cols,
                static_cast<float>(kInputHeight) / image.rows
            );
            const int new_w = static_cast<int>(std::round(image.cols * scale));
            const int new_h = static_cast<int>(std::round(image.rows * scale));
            cv::Mat resized;
            cv::resize(image, resized, cv::Size(new_w, new_h));
            const int pad_x = (kInputWidth - new_w) / 2;
            const int pad_y = (kInputHeight - new_h) / 2;

            std::vector<float> input_host(
                static_cast<size_t>(3) * kInputWidth * kInputHeight,
                kLetterboxFill
            );
            for (int y = 0; y < new_h; ++y) {
                for (int x = 0; x < new_w; ++x) {
                    const cv::Vec3b& pixel = resized.at<cv::Vec3b>(y, x);
                    for (int c = 0; c < 3; ++c) {
                        const size_t index = static_cast<size_t>(c) * kInputWidth * kInputHeight +
                                             static_cast<size_t>(y + pad_y) * kInputWidth +
                                             static_cast<size_t>(x + pad_x);
                        input_host[index] = static_cast<float>(pixel[c]) / 255.0F;
                    }
                }
            }

            const size_t input_bytes = input_host.size() * sizeof(float);
            const size_t output_bytes =
                static_cast<size_t>(kNumChannels) * kNumAnchors * sizeof(float);
            checkCuda(
                cudaMemcpyAsync(
                    input_device_,
                    input_host.data(),
                    input_bytes,
                    cudaMemcpyHostToDevice,
                    stream_
                ),
                "cudaMemcpyAsync H2D"
            );
            void* bindings[] = {input_device_, output_device_};
            if (!context_->enqueueV2(bindings, stream_, nullptr)) {
                throw std::runtime_error("enqueueV2 failed");
            }
            std::vector<float> output_host(static_cast<size_t>(kNumChannels) * kNumAnchors);
            checkCuda(
                cudaMemcpyAsync(
                    output_host.data(),
                    output_device_,
                    output_bytes,
                    cudaMemcpyDeviceToHost,
                    stream_
                ),
                "cudaMemcpyAsync D2H"
            );
            checkCuda(cudaStreamSynchronize(stream_), "cudaStreamSynchronize");

            publishDetections(msg, image, output_host, scale, pad_x, pad_y);
        } catch (const std::exception& e) {
            RCLCPP_ERROR(get_logger(), "detection failed: %s", e.what());
        }
    }

    void publishDetections(
        const sensor_msgs::msg::Image::ConstSharedPtr& msg, const cv::Mat& image,
        const std::vector<float>& output, float scale, int pad_x, int pad_y
    ) {
        std::vector<Candidate> candidates;
        for (int i = 0; i < kNumAnchors; ++i) {
            float best_score = 0.0F;
            int best_class = -1;
            for (int c = 0; c < kNumClasses; ++c) {
                const float score = output[static_cast<size_t>(4 + c) * kNumAnchors + i];
                if (score > best_score) {
                    best_score = score;
                    best_class = c;
                }
            }
            if (best_score < confidence_threshold_) {
                continue;
            }
            Candidate candidate;
            candidate.cx = (output[static_cast<size_t>(0) * kNumAnchors + i] - pad_x) / scale;
            candidate.cy = (output[static_cast<size_t>(1) * kNumAnchors + i] - pad_y) / scale;
            candidate.w = output[static_cast<size_t>(2) * kNumAnchors + i] / scale;
            candidate.h = output[static_cast<size_t>(3) * kNumAnchors + i] / scale;
            const float x1 = std::clamp(
                candidate.cx - candidate.w * 0.5F,
                0.0F,
                static_cast<float>(msg->width - 1)
            );
            const float y1 = std::clamp(
                candidate.cy - candidate.h * 0.5F,
                0.0F,
                static_cast<float>(msg->height - 1)
            );
            const float x2 = std::clamp(
                candidate.cx + candidate.w * 0.5F,
                0.0F,
                static_cast<float>(msg->width - 1)
            );
            const float y2 = std::clamp(
                candidate.cy + candidate.h * 0.5F,
                0.0F,
                static_cast<float>(msg->height - 1)
            );
            candidate.cx = (x1 + x2) * 0.5F;
            candidate.cy = (y1 + y2) * 0.5F;
            candidate.w = x2 - x1;
            candidate.h = y2 - y1;
            candidate.score = best_score;
            candidate.class_id = best_class;
            candidates.push_back(candidate);
        }

        std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
            return a.score > b.score;
        });
        std::vector<Candidate> selected;
        std::vector<bool> suppressed(candidates.size(), false);
        for (size_t i = 0; i < candidates.size(); ++i) {
            if (suppressed[i]) {
                continue;
            }
            selected.push_back(candidates[i]);
            if (static_cast<int>(selected.size()) >= max_detections_) {
                break;
            }
            for (size_t j = i + 1; j < candidates.size(); ++j) {
                if (!suppressed[j] && iou(candidates[i], candidates[j]) > nms_iou_threshold_) {
                    suppressed[j] = true;
                }
            }
        }

        vision_msgs::msg::Detection2DArray detections;
        detections.header = msg->header;
        for (const Candidate& candidate : selected) {
            vision_msgs::msg::Detection2D detection;
            detection.header = msg->header;
            detection.bbox.center.position.x = candidate.cx;
            detection.bbox.center.position.y = candidate.cy;
            detection.bbox.center.theta = 0.0F;
            detection.bbox.size_x = candidate.w;
            detection.bbox.size_y = candidate.h;
            vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
            hypothesis.hypothesis.class_id = std::to_string(candidate.class_id);
            hypothesis.hypothesis.score = candidate.score;
            detection.results.push_back(hypothesis);
            detections.detections.push_back(detection);
        }
        publisher_->publish(detections);
        publishAnnotatedImage(msg, image, selected);
    }

    void publishAnnotatedImage(
        const sensor_msgs::msg::Image::ConstSharedPtr& msg, const cv::Mat& image,
        const std::vector<Candidate>& selected
    ) {
        if (!annotated_publisher_) {
            return;
        }
        cv::Mat annotated = image.clone();
        const cv::Scalar box_color(0, 255, 0);
        for (const Candidate& candidate : selected) {
            const int x1 = static_cast<int>(std::lround(candidate.cx - candidate.w * 0.5F));
            const int y1 = static_cast<int>(std::lround(candidate.cy - candidate.h * 0.5F));
            const int x2 = static_cast<int>(std::lround(candidate.cx + candidate.w * 0.5F));
            const int y2 = static_cast<int>(std::lround(candidate.cy + candidate.h * 0.5F));
            cv::rectangle(annotated, cv::Point(x1, y1), cv::Point(x2, y2), box_color, 2);
            char label[64];
            std::snprintf(
                label,
                sizeof(label),
                "#%d %.2f",
                candidate.class_id,
                static_cast<double>(candidate.score)
            );
            const int text_y = std::max(y1 - 6, 12);
            cv::putText(
                annotated,
                label,
                cv::Point(x1, text_y),
                cv::FONT_HERSHEY_SIMPLEX,
                0.5,
                box_color,
                1,
                cv::LINE_AA
            );
        }
        auto annotated_msg = cv_bridge::CvImage(msg->header, "rgb8", annotated).toImageMsg();
        annotated_publisher_->publish(*annotated_msg);
    }

    TrtLogger logger_;
    std::string engine_path_;
    std::string input_topic_;
    std::string output_topic_;
    std::string annotated_topic_;
    float confidence_threshold_ = 0.25F;
    float nms_iou_threshold_ = 0.45F;
    int max_detections_ = 100;

    nvinfer1::IRuntime* runtime_ = nullptr;
    nvinfer1::ICudaEngine* engine_ = nullptr;
    nvinfer1::IExecutionContext* context_ = nullptr;
    int input_index_ = -1;
    int output_index_ = -1;
    void* input_device_ = nullptr;
    void* output_device_ = nullptr;
    cudaStream_t stream_ = nullptr;

    rclcpp::Publisher<vision_msgs::msg::Detection2DArray>::SharedPtr publisher_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr annotated_publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
};

} // namespace

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    try {
        auto node = std::make_shared<DetectorNode>();
        rclcpp::spin(node);
    } catch (const std::exception& e) {
        RCLCPP_FATAL(rclcpp::get_logger("semantic_detector"), "startup failed: %s", e.what());
        rclcpp::shutdown();
        return 1;
    }
    rclcpp::shutdown();
    return 0;
}
