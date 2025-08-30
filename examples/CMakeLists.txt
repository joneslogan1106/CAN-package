# Examples CMakeLists.txt

# Basic CAN Example
add_executable(basic_can_example basic_can_example.cpp)
target_link_libraries(basic_can_example can_processing_library)

# Install examples
install(TARGETS basic_can_example
    RUNTIME DESTINATION bin/examples
)