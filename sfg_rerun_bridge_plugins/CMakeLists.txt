cmake_minimum_required(VERSION 3.8)
project(sfg_rerun_bridge_plugins)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(pluginlib REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(sfg_rerun_bridge_core REQUIRED)
find_package(sfg_utils REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
sfg_utils__add_library("${PROJECT_NAME}"
  SOURCES
  "src/camera_visualizer.cpp"
  "src/point_cloud2_visualizer.cpp"
  "src/tf_tree_visualizer.cpp"
  AMENT_DEPENDENCIES
  pluginlib
  sensor_msgs
  sfg_rerun_bridge_core
  tf2_geometry_msgs
  tf2_ros
)
pluginlib_export_plugin_description_file(sfg_rerun_bridge_core "plugins.xml")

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