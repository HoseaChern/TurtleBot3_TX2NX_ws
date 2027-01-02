"""M2 传感器可视化样本采集脚本.

D435 模式: 订阅彩色与深度图像话题, 保存彩色 PNG 与深度伪彩色 PNG, 输出深度有效像素比例.
RPLIDAR 模式: 订阅 /scan, 保存 CSV 与极坐标渲染 PNG, 输出有效距离点数.
在 NX 容器内运行, 只依赖 rclpy, cv_bridge, OpenCV 与 numpy.
"""

import argparse
import csv
import math
import sys
import time

from pathlib import Path

import cv2
import numpy as np
import rclpy

from cv_bridge import CvBridge
from rclpy.node import Node
from sensor_msgs.msg import Image, LaserScan


class VisualCapture(Node):
    """接收指定传感器话题并保存可视化证据."""

    def __init__(self, args: argparse.Namespace) -> None:
        super().__init__("m2_visual_capture")
        self.args = args
        self.bridge = CvBridge()
        self.color_msg: Image | None = None
        self.depth_msg: Image | None = None
        self.scan_msg: LaserScan | None = None
        if args.mode == "d435":
            self.create_subscription(Image, args.color_topic, self._on_color, 10)
            self.create_subscription(Image, args.depth_topic, self._on_depth, 10)
        else:
            self.create_subscription(LaserScan, args.scan_topic, self._on_scan, 10)

    def _on_color(self, msg: Image) -> None:
        self.color_msg = msg

    def _on_depth(self, msg: Image) -> None:
        self.depth_msg = msg

    def _on_scan(self, msg: LaserScan) -> None:
        self.scan_msg = msg

    def ready(self) -> bool:
        if self.args.mode == "d435":
            return self.color_msg is not None and self.depth_msg is not None
        return self.scan_msg is not None


def capture_d435(node: VisualCapture, args: argparse.Namespace) -> None:
    """保存彩色与深度图像并输出统计."""
    assert node.color_msg is not None and node.depth_msg is not None
    output_dir = Path(args.output_dir)
    color = node.bridge.imgmsg_to_cv2(node.color_msg, desired_encoding="bgr8")
    depth = node.bridge.imgmsg_to_cv2(node.depth_msg, desired_encoding="passthrough")
    color_path = output_dir / f"{args.prefix}-d435-color.png"
    depth_path = output_dir / f"{args.prefix}-d435-depth.png"
    if not cv2.imwrite(str(color_path), color):
        raise RuntimeError(f"failed to write {color_path}")

    depth_array = np.asarray(depth)
    valid_values = depth_array[depth_array > 0]
    valid_ratio = float(valid_values.size) / float(depth_array.size) if depth_array.size else 0.0
    if valid_values.size == 0:
        raise RuntimeError("depth image has no valid pixels")
    high = float(np.percentile(valid_values, 99.0))
    normalized = np.clip(depth_array.astype(np.float32), 0.0, high) / high
    depth_vis = cv2.applyColorMap((normalized * 255.0).astype(np.uint8), cv2.COLORMAP_JET)
    if not cv2.imwrite(str(depth_path), depth_vis):
        raise RuntimeError(f"failed to write {depth_path}")
    print(
        f"d435 color={color.shape[1]}x{color.shape[0]} "
        f"depth={depth_array.shape[1]}x{depth_array.shape[0]} "
        f"depth_valid_ratio={valid_ratio:.4f} "
        f"depth_nonzero_min={int(valid_values.min())} depth_nonzero_max={int(valid_values.max())}"
    )


def capture_rplidar(node: VisualCapture, args: argparse.Namespace) -> None:
    """保存扫描 CSV 与极坐标 PNG 并输出统计."""
    assert node.scan_msg is not None
    scan = node.scan_msg
    output_dir = Path(args.output_dir)
    csv_path = output_dir / f"{args.prefix}-rplidar-scan.csv"
    png_path = output_dir / f"{args.prefix}-rplidar-scan.png"
    ranges = np.asarray(scan.ranges, dtype=np.float32)
    angles = scan.angle_min + np.arange(ranges.size, dtype=np.float32) * scan.angle_increment
    intensities = (
        np.asarray(scan.intensities, dtype=np.float32)
        if len(scan.intensities) == ranges.size
        else np.zeros(ranges.size, dtype=np.float32)
    )
    finite_mask = np.isfinite(ranges) & (ranges > 0.0)
    with csv_path.open("w", newline="") as csv_file:
        writer = csv.writer(csv_file)
        writer.writerow(["angle_rad", "range_m", "intensity"])
        for angle, range_m, intensity in zip(angles, ranges, intensities, strict=False):
            writer.writerow([f"{angle:.6f}", f"{range_m:.6f}", f"{intensity:.3f}"])

    size = 640
    center = size // 2
    max_range = float(scan.range_max) if scan.range_max > 0 else float(np.max(ranges[finite_mask], initial=1.0))
    scale = (center - 10) / max_range
    canvas = np.full((size, size, 3), 255, dtype=np.uint8)
    cv2.circle(canvas, (center, center), center - 10, (220, 220, 220), 1)
    points: list[tuple[int, int]] = []
    for index in range(ranges.size):
        if not finite_mask[index]:
            points.append(None)
            continue
        radius = float(ranges[index]) * scale
        x = int(round(center + radius * math.cos(float(angles[index]))))
        y = int(round(center - radius * math.sin(float(angles[index]))))
        points.append((x, y))
    for previous, current in zip(points, points[1:], strict=False):
        if previous is not None and current is not None:
            cv2.line(canvas, previous, current, (0, 160, 0), 2)
    for point in points:
        if point is not None:
            cv2.circle(canvas, point, 2, (0, 0, 220), -1)
    if not cv2.imwrite(str(png_path), canvas):
        raise RuntimeError(f"failed to write {png_path}")
    finite_angles = angles[finite_mask]
    angle_range = float(finite_angles.max() - finite_angles.min()) if finite_angles.size else 0.0
    print(
        f"rplidar ranges={ranges.size} finite={int(finite_mask.sum())} "
        f"angle_min={float(scan.angle_min):.4f} angle_max={float(scan.angle_max):.4f} "
        f"finite_angle_span={angle_range:.4f} range_max={max_range:.3f}"
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=["d435", "rplidar"], required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--prefix", default="m2")
    parser.add_argument("--color-topic", default="/camera/camera/color/image_raw")
    parser.add_argument("--depth-topic", default="/camera/camera/depth/image_rect_raw")
    parser.add_argument("--scan-topic", default="/scan")
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)

    rclpy.init()
    node = VisualCapture(args)
    deadline = time.monotonic() + args.timeout
    try:
        while time.monotonic() < deadline and not node.ready():
            rclpy.spin_once(node, timeout_sec=0.1)
        if not node.ready():
            print(f"timeout waiting for {args.mode} data", file=sys.stderr)
            print(f"available topics: {node.get_topic_names_and_types()}", file=sys.stderr)
            return 1
        if args.mode == "d435":
            capture_d435(node, args)
        else:
            capture_rplidar(node, args)
        return 0
    except (RuntimeError, ValueError) as error:
        print(f"capture failed: {error}", file=sys.stderr)
        return 1
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    sys.exit(main())
