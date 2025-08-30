#include <gtest/gtest.h>
#include "can_protocols/internal_protocol.hpp"
#include "can_protocols/canopen_protocol.hpp"
#include "can_protocols/ctre_protocol.hpp"

class ProtocolTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup test CAN frame
        test_frame_.frame.can_id = 0x100;
        test_frame_.frame.can_dlc = 8;
        test_frame_.frame.data[0] = 0x01; // Motor ID
        test_frame_.frame.data[1] = 0x01; // Enabled
        test_frame_.frame.data[2] = 0x00; // Velocity bytes
        test_frame_.frame.data[3] = 0x00;
        test_frame_.frame.data[4] = 0x00;
        test_frame_.frame.data[5] = 0x00;
        test_frame_.frame.data[6] = 0x02; // Control mode
        test_frame_.frame.data[7] = 0x00; // Reserved
        test_frame_.interface_name = "test";
    }

    can_core::CANFrame test_frame_;
};

TEST_F(ProtocolTest, InternalProtocolBasics) {
    can_protocols::InternalProtocol protocol;
    
    EXPECT_EQ(protocol.get_protocol_name(), "Internal");
    EXPECT_TRUE(protocol.initialize());
    
    auto handled_ids = protocol.get_handled_ids();
    EXPECT_FALSE(handled_ids.empty());
    
    EXPECT_TRUE(protocol.handles_id(0x100)); // System status ID
    EXPECT_FALSE(protocol.handles_id(0x999)); // Random ID
}

TEST_F(ProtocolTest, InternalProtocolDecoding) {
    can_protocols::InternalProtocol protocol;
    can_core::DecodeResult result;
    
    auto decoded = protocol.decode_frame(test_frame_, result);
    
    EXPECT_EQ(result, can_core::DecodeResult::SUCCESS);
    EXPECT_TRUE(decoded.has_value());
    
    // Should decode to SystemHealth for ID 0x100
    EXPECT_TRUE(std::holds_alternative<can_core::message_types::SystemHealth>(*decoded));
}

TEST_F(ProtocolTest, CANopenProtocolBasics) {
    can_protocols::CANopenProtocol protocol;
    
    EXPECT_EQ(protocol.get_protocol_name(), "CANopen");
    EXPECT_TRUE(protocol.initialize());
    
    auto info = protocol.get_protocol_info();
    EXPECT_EQ(info["protocol_name"], "CANopen");
}

TEST_F(ProtocolTest, CTREProtocolBasics) {
    can_protocols::CTREProtocol protocol;
    
    EXPECT_EQ(protocol.get_protocol_name(), "CTRE");
    EXPECT_TRUE(protocol.initialize());
    
    auto info = protocol.get_protocol_info();
    EXPECT_EQ(info["protocol_name"], "CTRE");
}

TEST_F(ProtocolTest, MessageValidation) {
    can_protocols::InternalProtocol protocol;
    
    // Create a test message
    can_core::message_types::MotorStatus motor_msg;
    motor_msg.motor_id = 1;
    motor_msg.enabled = true;
    
    can_core::DecodedMessage message = motor_msg;
    
    EXPECT_TRUE(protocol.validate_message(message));
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}