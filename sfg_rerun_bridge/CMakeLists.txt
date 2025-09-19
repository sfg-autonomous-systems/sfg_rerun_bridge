cmake_minimum_required(VERSION 3.8)
project(sfg_rerun_bridge)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

cmake_policy(SET CMP0072 NEW)

# ########################################################################################################
# Find dependencies.                                                                                     #
# ########################################################################################################
find_package(ament_cmake REQUIRED)
find_package(magic_enum CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(rcutils REQUIRED)
find_package(sfg_rerun_bridge_core REQUIRED)
find_package(sfg_rerun_bridge_msgs REQUIRED)
find_package(sfg_utils REQUIRED)
find_package(SDL2 REQUIRED)

find_library(UUID_LIBRARY NAMES uuid)

include(FetchContent)
FetchContent_Declare(
  imgui
  GIT_REPOSITORY "https://github.com/ocornut/imgui.git"
  GIT_TAG v1.92.2b
)
FetchContent_Populate(imgui)
add_library(imgui STATIC
  "${imgui_SOURCE_DIR}/imgui.cpp"
  "${imgui_SOURCE_DIR}/imgui_demo.cpp"
  "${imgui_SOURCE_DIR}/imgui_draw.cpp"
  "${imgui_SOURCE_DIR}/imgui_tables.cpp"
  "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
  "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp"
  "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
  "${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp"
)
target_include_directories(imgui PUBLIC
  $<BUILD_INTERFACE:${imgui_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(imgui PUBLIC SDL2::SDL2 OpenGL::GL)
set_target_properties(imgui PROPERTIES POSITION_INDEPENDENT_CODE ON)

FetchContent_Declare(
  stduuid
  GIT_REPOSITORY "https://github.com/mariusbancila/stduuid.git"
  GIT_TAG v1.2.3
)
FetchContent_MakeAvailable(stduuid)
target_compile_definitions(stduuid INTERFACE UUID_SYSTEM_GENERATOR)

# ########################################################################################################
# Add nodes and libraries.                                                                               #
# ########################################################################################################
sfg_utils__add_component("bridge" "${PROJECT_NAME}::Bridge"
  SOURCES
  "src/bridge_component.cpp"
  "src/bridge_gui.cpp"
  "src/bridge.cpp"
  "src/gui_elements/gui_element.cpp"
  "src/gui_elements/visualizer.cpp"
  "src/gui_elements/ros_parameters/bool_parameter.cpp"
  "src/gui_elements/ros_parameters/double_parameter.cpp"
  "src/gui_elements/ros_parameters/int_parameter.cpp"
  "src/gui_elements/ros_parameters/parameter_factory.cpp"
  "src/gui_elements/ros_parameters/qos_reliability_parameter.cpp"
  "src/gui_elements/ros_parameters/string_parameter.cpp"
  AMENT_DEPENDENCIES
  rclcpp
  rclcpp_components
  sfg_rerun_bridge_core
  sfg_rerun_bridge_msgs
  sfg_utils
  SYSTEM_DEPENDENCIES
  imgui
  magic_enum::magic_enum
  OpenGL::GL
  SDL2::SDL2
  stduuid
  "${UUID_LIBRARY}"
  ADDITIONAL_INSTALL_TARGETS
  imgui
  stduuid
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