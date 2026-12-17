cmake_minimum_required(VERSION 3.20)
project(sfg_rerun_bridge_core_plugins)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(assimp REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(eigen3_cmake_module REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(message_filters REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS core imgcodecs imgproc)
find_package(pluginlib REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rcpputils REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(sfg_rerun_bridge_core REQUIRED)
find_package(sfg_utils REQUIRED)
find_package(std_msgs REQUIRED)
find_package(tf2_msgs REQUIRED)
find_package(urdf REQUIRED)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
sfg_utils__add_library("${PROJECT_NAME}"
  SOURCES
  "src/depth_camera_visualizer.cpp"
  "src/intensity_camera_visualizer.cpp"
  "src/point_cloud_visualizer.cpp"
  "src/robot_description_visualizer.cpp"
  "src/spatial_camera_visualizer.cpp"
  "src/tf_tree_visualizer.cpp"
  DEPENDENCIES
  PUBLIC
  assimp::assimp
  message_filters::message_filters
  rclcpp::rclcpp
  sensor_msgs::sensor_msgs
  sfg_rerun_bridge_core::sfg_rerun_bridge_core
  std_msgs::std_msgs
  tf2_msgs::tf2_msgs
  urdf::urdf
  PRIVATE
  ament_index_cpp::ament_index_cpp
  cv_bridge::cv_bridge
  Eigen3::Eigen
  opencv_core
  opencv_imgcodecs
  opencv_imgproc
  pluginlib::pluginlib
  rcpputils::rcpputils
  sfg_utils::sfg_utils
  EXPORT_DEPENDENCIES
  assimp
  message_filters
  rclcpp
  sensor_msgs
  sfg_rerun_bridge_core
  std_msgs
  tf2_msgs
  urdf
)
pluginlib_export_plugin_description_file("sfg_rerun_bridge_core" "plugins.xml")

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)

  # The following line skips the linter which checks for copyrights.
  # Comment the line when a copyright and license is added to all source files.
  set(ament_cmake_copyright_FOUND TRUE)

  # The following line skips cpplint (only works in a git repo).
  # Comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files.
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
