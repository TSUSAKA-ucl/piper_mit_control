cmake_minimum_required(VERSION 3.8)
project(piper_hardware_interface)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
# find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
# find_package(control_msgs REQUIRED)
find_package(hardware_interface REQUIRED)
# find_package(ros2_control REQUIRED)
find_package(agx_arm_msgs REQUIRED)
# find_package(ament_cmake_python REQUIRED)

add_library(${PROJECT_NAME} SHARED
  src/piper_mit_system.cpp
)
add_library(piper_fast_interface SHARED
  src/piper_fast_system.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_include_directories(piper_fast_interface PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(${PROJECT_NAME}
  rclcpp
  hardware_interface
  pluginlib
  sensor_msgs
  agx_arm_msgs
)
ament_target_dependencies(piper_fast_interface
  rclcpp
  hardware_interface
  pluginlib
  sensor_msgs
  agx_arm_msgs
)

pluginlib_export_plugin_description_file(hardware_interface piper_hardware_interface.xml)

install(
  TARGETS ${PROJECT_NAME} piper_fast_interface
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY include/
  DESTINATION include
)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(
  rclcpp
  hardware_interface
  pluginlib
  sensor_msgs
  agx_arm_msgs
)


if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
