from pathlib import Path

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config_path = Path(get_package_share_directory("semantic_detector")) / "config" / "detector.yaml"
    return LaunchDescription(
        [
            Node(
                package="semantic_detector",
                executable="detector_node",
                name="detector_node",
                output="screen",
                parameters=[str(config_path)],
            )
        ]
    )
