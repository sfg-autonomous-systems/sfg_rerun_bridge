cmake_minimum_required(VERSION 3.20)
project(sfg_rerun_bridge_core)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(message_filters REQUIRED)
find_package(pluginlib REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sfg_pluginlib REQUIRED)
find_package(sfg_utils REQUIRED)

include(FetchContent)
FetchContent_Declare(rerun_sdk
  URL "https://github.com/rerun-io/rerun/releases/download/0.45.0/rerun_cpp_sdk.zip"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(rerun_sdk)
set_target_properties(rerun_sdk PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
sfg_utils__add_library("${PROJECT_NAME}"
  SOURCES
  "src/parameter_utils.cpp"
  "src/visualizer_manager.cpp"
  "src/visualizer_plugin_base.cpp"
  "src/visualizer.cpp"
  DEPENDENCIES
  PUBLIC
  message_filters::message_filters
  pluginlib::pluginlib
  rclcpp::rclcpp
  rerun_sdk
  sfg_utils::sfg_utils
  PRIVATE
  sfg_pluginlib::sfg_pluginlib
  EXPORT_DEPENDENCIES
  message_filters
  pluginlib
  rclcpp
  rerun_sdk
  sfg_utils
  ADDITIONAL_INSTALL_TARGETS
  rerun_sdk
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
