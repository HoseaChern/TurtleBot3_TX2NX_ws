cmake_minimum_required(VERSION 3.8)
project(semantic_detector)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

add_executable(detector_node src/detector_node.cpp)
target_include_directories(detector_node PRIVATE
  /opt/cuda/include
  /opt/cuda/targets/aarch64-linux/include
  ${OpenCV_INCLUDE_DIRS})
target_compile_options(detector_node PRIVATE -idirafter /opt/host-include)
target_compile_features(detector_node PRIVATE cxx_std_17)
ament_target_dependencies(detector_node rclcpp sensor_msgs vision_msgs cv_bridge)

target_link_directories(detector_node PRIVATE
  /opt/cuda/lib64
  /opt/cuda/targets/aarch64-linux/lib
  /usr/lib/aarch64-linux-gnu
  /usr/lib/aarch64-linux-gnu/tegra)
target_link_options(detector_node PRIVATE
  -Wl,-rpath-link,/usr/lib/aarch64-linux-gnu/tegra
  -Wl,--allow-shlib-undefined)
target_link_libraries(detector_node
  ${OpenCV_LIBS}
  cudart
  -l:libnvinfer.so.8)

install(TARGETS detector_node
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY
  config
  launch
  DESTINATION share/${PROJECT_NAME})

ament_package()
