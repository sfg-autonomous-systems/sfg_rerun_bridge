cmake_minimum_required(VERSION 3.8)
project(sfg_rerun_bridge_gui_plugins)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

cmake_policy(SET CMP0072 NEW)

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(pluginlib REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sfg_imgui_vendor REQUIRED)
find_package(sfg_rerun_bridge_gui REQUIRED)
find_package(sfg_utils REQUIRED)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
sfg_utils__add_library("${PROJECT_NAME}"
  SOURCES
  "src/bool_parameter_value_gui.cpp"
  "src/double_parameter_value_gui.cpp"
  "src/dropdown_parameter_value_gui.cpp"
  "src/int_parameter_value_gui.cpp"
  "src/string_parameter_value_gui.cpp"
  "src/topic_name_parameter_value_gui.cpp"
  "src/unsupported_parameter_value_gui.cpp"
  DEPENDENCIES
  PUBLIC
  rclcpp::rclcpp
  sfg_rerun_bridge_gui::sfg_rerun_bridge_gui
  PRIVATE
  pluginlib::pluginlib
  sfg_imgui_vendor::sfg_imgui_vendor
  sfg_utils::sfg_utils
  EXPORT_DEPENDENCIES
  rclcpp
  sfg_rerun_bridge_gui
)
pluginlib_export_plugin_description_file("sfg_rerun_bridge_gui" "plugins.xml")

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
