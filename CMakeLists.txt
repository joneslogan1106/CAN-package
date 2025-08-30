cmake_minimum_required(VERSION 3.16)
project(can_processing_library VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build options
option(BUILD_ROS2 "Build with ROS2 support" OFF)
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_TOOLS "Build development tools" ON)

# Find packages
find_package(Threads REQUIRED)

if(BUILD_ROS2)
    find_package(ament_cmake REQUIRED)
    find_package(rclcpp REQUIRED)
endif()

if(BUILD_TESTS)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/03597a01ee50ed33e9fd7188ec8e5ef0a4c8bb8c.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

# Include directories
include_directories(include)
include_directories(generated)

# Core library sources
set(CAN_CORE_SOURCES
    src/can_core/can_router.cpp
    src/can_core/can_client.cpp
    src/can_core/can_mirror.cpp
    src/can_core/socket_config.cpp
    src/can_core/epoll_event_loop.cpp
    src/can_core/socket_can.cpp
)

set(CAN_PROTOCOLS_SOURCES
    src/can_protocols/canopen_protocol.cpp
    src/can_protocols/ctre_protocol.cpp
    src/can_protocols/internal_protocol.cpp
)

# Create main library
add_library(can_processing_library STATIC
    ${CAN_CORE_SOURCES}
    ${CAN_PROTOCOLS_SOURCES}
)

target_link_libraries(can_processing_library
    Threads::Threads
)

# Compiler flags
target_compile_options(can_processing_library PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g -O0>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
)

# Tools
if(BUILD_TOOLS)
    add_subdirectory(tools)
endif()

# Examples
add_subdirectory(examples)

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# ROS2 integration
if(BUILD_ROS2)
    ament_target_dependencies(can_processing_library rclcpp)
    ament_package()
endif()

# Install targets
install(TARGETS can_processing_library
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

install(DIRECTORY generated/
    DESTINATION include/generated
    FILES_MATCHING PATTERN "*.hpp"
)