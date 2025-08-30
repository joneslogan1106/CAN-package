#include <gtest/gtest.h>
#include "can_core/socket_can.hpp"

class SocketCANTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_.interface_name = "vcan0";
        config_.receive_timeout = std::chrono::milliseconds(100);
    }

    can_core::SocketConfig config_;
};

TEST_F(SocketCANTest, ConfigurationTest) {
    can_core::SocketCAN socket(config_);
    
    EXPECT_EQ(socket.get_config().interface_name, "vcan0");
    EXPECT_EQ(socket.get_config().receive_timeout.count(), 100);
    EXPECT_FALSE(socket.is_initialized());
}

TEST_F(SocketCANTest, SocketCreation) {
    can_core::SocketCAN socket(config_);
    
    // Note: This will fail if vcan0 doesn't exist
    // In a production test, we'd mock the socket operations
    EXPECT_FALSE(socket.is_initialized());
    
    // Test that get_socket_fd returns -1 when not initialized
    EXPECT_EQ(socket.get_socket_fd(), -1);
}

TEST_F(SocketCANTest, MoveSemantics) {
    can_core::SocketCAN socket1(config_);
    can_core::SocketCAN socket2 = std::move(socket1);
    
    EXPECT_EQ(socket2.get_config().interface_name, "vcan0");
    EXPECT_EQ(socket1.get_socket_fd(), -1); // Moved-from object should be invalid
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}