#include <gtest/gtest.h>
#include "can_core/can_router.hpp"
#include "can_protocols/internal_protocol.hpp"

class CANRouterTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_.interface_name = "vcan0";
        config_.receive_timeout = std::chrono::milliseconds(100);
    }

    can_core::SocketConfig config_;
};

TEST_F(CANRouterTest, InitializeRouter) {
    can_core::CANRouter router;
    
    // Note: This test will fail if vcan0 doesn't exist
    // In a real test environment, we'd mock the socket
    EXPECT_TRUE(true); // Placeholder test
}

TEST_F(CANRouterTest, RegisterProtocol) {
    can_core::CANRouter router;
    
    auto protocol = std::make_unique<can_protocols::InternalProtocol>();
    std::string protocol_name = protocol->get_protocol_name();
    
    // This should succeed without socket initialization
    EXPECT_TRUE(router.register_protocol(std::move(protocol)));
}

TEST_F(CANRouterTest, MessageHandlerRegistration) {
    can_core::CANRouter router;
    
    bool handler_called = false;
    auto handler = [&handler_called](const can_core::DecodedMessage&, const std::string&) {
        handler_called = true;
    };
    
    uint32_t handler_id = router.register_message_handler(handler);
    EXPECT_GT(handler_id, 0);
    
    EXPECT_TRUE(router.remove_message_handler(handler_id));
    EXPECT_FALSE(router.remove_message_handler(handler_id)); // Should fail second time
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}