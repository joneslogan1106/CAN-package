# Test CMakeLists.txt

# Basic functionality tests
add_executable(test_can_router test_can_router.cpp)
target_link_libraries(test_can_router can_processing_library gtest gtest_main)

add_executable(test_socket_can test_socket_can.cpp)
target_link_libraries(test_socket_can can_processing_library gtest gtest_main)

add_executable(test_protocols test_protocols.cpp)
target_link_libraries(test_protocols can_processing_library gtest gtest_main)

# Register tests with CTest
add_test(NAME CANRouterTest COMMAND test_can_router)
add_test(NAME SocketCANTest COMMAND test_socket_can)
add_test(NAME ProtocolsTest COMMAND test_protocols)