"""M3 检测可视化样本采集脚本.

订阅 semantic_detector 发布的带框标注图像与检测结果, 保存标注 PNG,
并输出检测数量, 类别编号与置信度. 在 NX 容器内运行.
"""

import argparse
import sys
import time

from pathlib import Path

import cv2
import rclpy

from cv_bridge import CvBridge
from rclpy.node import Node
from sensor_msgs.msg import Image
from vision_msgs.msg import Detection2DArray


class DetectorCapture(Node):
    """接收标注图像与检测消息并等待有效样本."""

    def __init__(self, args: argparse.Namespace) -> None:
        super().__init__("m3_visual_capture")
        self.args = args
        self.bridge = CvBridge()
        self.annotated_msg: Image | None = None
        self.detections_msg: Detection2DArray | None = None
        self.nonempty_detection_seen = False
        self.create_subscription(Image, args.annotated_topic, self._on_image, 10)
        self.create_subscription(Detection2DArray, args.detection_topic, self._on_detections, 10)

    def _on_image(self, msg: Image) -> None:
        if not self.args.require_detections or self.nonempty_detection_seen:
            self.annotated_msg = msg

    def _on_detections(self, msg: Detection2DArray) -> None:
        self.detections_msg = msg
        if len(msg.detections) > 0:
            self.nonempty_detection_seen = True

    def ready(self) -> bool:
        return (
            self.annotated_msg is not None
            and self.detections_msg is not None
            and (not self.args.require_detections or self.nonempty_detection_seen)
        )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--prefix", default="m3")
    parser.add_argument("--annotated-topic", default="/semantic_detector/annotated_image")
    parser.add_argument("--detection-topic", default="/semantic_detector/detections")
    parser.add_argument("--require-detections", action="store_true")
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)

    rclpy.init()
    node = DetectorCapture(args)
    deadline = time.monotonic() + args.timeout
    try:
        while time.monotonic() < deadline and not node.ready():
            rclpy.spin_once(node, timeout_sec=0.1)
        if not node.ready():
            print("timeout waiting for annotated detection data", file=sys.stderr)
            print(
                f"available topics: {node.get_topic_names_and_types()}",
                file=sys.stderr,
            )
            return 1
        assert node.annotated_msg is not None
        assert node.detections_msg is not None
        image = node.bridge.imgmsg_to_cv2(node.annotated_msg, desired_encoding="bgr8")
        png_path = Path(args.output_dir) / f"{args.prefix}-annotated.png"
        if not cv2.imwrite(str(png_path), image):
            raise RuntimeError(f"failed to write {png_path}")
        labels = []
        for detection in node.detections_msg.detections:
            if not detection.results:
                continue
            hypothesis = detection.results[0].hypothesis
            labels.append(f"{hypothesis.class_id}:{hypothesis.score:.4f}")
        print(
            f"annotated={image.shape[1]}x{image.shape[0]} "
            f"detections={len(node.detections_msg.detections)} "
            f"labels={','.join(labels) if labels else 'none'}"
        )
        for detection in node.detections_msg.detections:
            print(
                "bbox "
                f"center=({detection.bbox.center.position.x:.1f},"
                f"{detection.bbox.center.position.y:.1f}) "
                f"size=({detection.bbox.size_x:.1f},"
                f"{detection.bbox.size_y:.1f})"
            )
        return 0
    except (RuntimeError, ValueError) as error:
        print(f"capture failed: {error}", file=sys.stderr)
        return 1
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    sys.exit(main())
