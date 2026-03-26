cmake_minimum_required(VERSION 3.8)
project(ydlidar)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(ament_cmake_gtest REQUIRED)

set(SDK_PATH "${PROJECT_SOURCE_DIR}/sdk")

file(GLOB SDK_SRC
  "${SDK_PATH}/src/impl/unix/*.cpp"
  "${SDK_PATH}/src/*.cpp"
  "${SDK_PATH}/src/*.c"
)

add_library(ydlidar_sdk STATIC ${SDK_SRC})
target_include_directories(ydlidar_sdk PUBLIC
  ${PROJECT_SOURCE_DIR}/src
  ${PROJECT_SOURCE_DIR}/sdk/include
  ${PROJECT_SOURCE_DIR}/sdk/src
)

add_executable(ydlidar_node
  src/ydlidar_node.cpp
  src/ydlidar_helpers.cpp
)
target_link_libraries(ydlidar_node ydlidar_sdk)
ament_target_dependencies(ydlidar_node rclcpp sensor_msgs)

add_executable(ydlidar_client src/ydlidar_client.cpp)
ament_target_dependencies(ydlidar_client rclcpp sensor_msgs)

if(BUILD_TESTING)
  ament_add_gtest(ydlidar_helpers_test
    test/ydlidar_helpers_test.cpp
    src/ydlidar_helpers.cpp
  )
  if(TARGET ydlidar_helpers_test)
    target_include_directories(ydlidar_helpers_test PRIVATE
      ${PROJECT_SOURCE_DIR}/src
      ${PROJECT_SOURCE_DIR}/sdk/include
      ${PROJECT_SOURCE_DIR}/sdk/src
    )
    ament_target_dependencies(ydlidar_helpers_test sensor_msgs)
  endif()
endif()

install(TARGETS ydlidar_node ydlidar_client
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch startup sdk urdf meshes config
  DESTINATION share/${PROJECT_NAME}
  USE_SOURCE_PERMISSIONS
)

ament_package()
