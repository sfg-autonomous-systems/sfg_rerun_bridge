cmake_minimum_required(VERSION 3.8)
project(sfg_rerun_bridge)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(message_filters REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(sfg_utils REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)

include(FetchContent)
FetchContent_Declare(rerun_sdk
  URL "https://github.com/rerun-io/rerun/releases/download/0.24.1/rerun_cpp_sdk.zip")
FetchContent_MakeAvailable(rerun_sdk)
set_target_properties(rerun_sdk PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
set(target_name "${PROJECT_NAME}")
set(export_name "${target_name}_targets")
add_library("${target_name}" SHARED
  "src/message_visualizers/message_visualizer_handle.cpp"
  "src/message_visualizers/message_visualizer_base.cpp"
  "src/message_visualizers/message_visualizer_factory.cpp"
  "src/message_visualizers/plugins/camera_visualizer.cpp"
  "src/message_visualizers/plugins/point_cloud2_visualizer.cpp"
)
target_include_directories("${target_name}" PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_compile_features("${target_name}" PUBLIC c_std_99 cxx_std_17)
ament_target_dependencies("${target_name}" PUBLIC
  message_filters
  sensor_msgs
  sfg_utils
  tf2_geometry_msgs
  tf2_ros
)
target_link_libraries("${target_name}" PUBLIC
  rerun_sdk
)
install(DIRECTORY
  "include/"
  DESTINATION "include"
)
ament_export_include_directories("include")
install(
  TARGETS "${target_name}"
  EXPORT "${export_name}"
  LIBRARY DESTINATION "lib"
  ARCHIVE DESTINATION "lib"
  RUNTIME DESTINATION "bin"
  INCLUDES DESTINATION "include"
)
ament_export_libraries("${target_name}")
ament_export_targets("${export_name}" HAS_LIBRARY_TARGET)
ament_export_dependencies(rerun_sdk)

sfg_utils__add_component("visualizer" "${PROJECT_NAME}::Visualizer"
  SOURCES
  "src/visualizer.cpp"
  "src/visualizer_component.cpp"
  AMENT_DEPENDENCIES
  rclcpp
  rclcpp_components
  SYSTEM_DEPENDENCIES
  PRIVATE "${target_name}"
)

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