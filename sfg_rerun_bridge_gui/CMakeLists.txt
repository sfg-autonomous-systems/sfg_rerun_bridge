cmake_minimum_required(VERSION 3.8)
project(sfg_rerun_bridge_gui)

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
find_package(sfg_rerun_bridge_core REQUIRED)
find_package(sfg_utils REQUIRED)
find_package(SDL2 REQUIRED)

find_library(UUID_LIBRARY NAMES uuid)

include(CMakePackageConfigHelpers)
include(FetchContent)
include(GNUInstallDirs)

set(IMGUI_VERSION "1.92.3")
FetchContent_Declare(
  imgui
  GIT_REPOSITORY "https://github.com/ocornut/imgui.git"
  GIT_TAG "v${IMGUI_VERSION}"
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
set_target_properties(imgui PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(imgui PUBLIC
  $<BUILD_INTERFACE:${imgui_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(imgui PUBLIC SDL2::SDL2 OpenGL::GL)
install(
  TARGETS imgui
  EXPORT imguiTargets
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
  INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
install(
  DIRECTORY "${imgui_SOURCE_DIR}/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
  FILES_MATCHING
  PATTERN "*.h"
  PATTERN ".git" EXCLUDE
  PATTERN "examples" EXCLUDE
  PATTERN "docs" EXCLUDE
)
install(
  EXPORT imguiTargets
  FILE "imguiTargets.cmake"
  NAMESPACE "imgui::"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/imgui"
)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/imguiConfigVersion.cmake"
  VERSION ${IMGUI_VERSION}
  COMPATIBILITY AnyNewerVersion
)
configure_package_config_file(
  "cmake/imguiConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/imguiConfig.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/imgui"
)
install(
  FILES
  "${CMAKE_CURRENT_BINARY_DIR}/imguiConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/imguiConfigVersion.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/imgui"
)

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
sfg_utils__add_library("${PROJECT_NAME}"
  SOURCES
  "src/gui_element.cpp"
  "src/visualizer.cpp"
  "src/ros_parameters/bool_parameter.cpp"
  "src/ros_parameters/double_parameter.cpp"
  "src/ros_parameters/int_parameter.cpp"
  "src/ros_parameters/parameter_factory.cpp"
  "src/ros_parameters/qos_reliability_parameter.cpp"
  "src/ros_parameters/string_parameter.cpp"
  AMENT_DEPENDENCIES
  rclcpp
  sfg_rerun_bridge_core
  sfg_utils
  SYSTEM_DEPENDENCIES
  PUBLIC
  imgui
  magic_enum::magic_enum
  PRIVATE
  stduuid
  "${UUID_LIBRARY}"
  EXPORT_DEPENDENCIES
  imgui
  magic_enum
  ADDITIONAL_INSTALL_TARGETS
  imgui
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