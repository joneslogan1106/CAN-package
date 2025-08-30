#include "can_core/can_client.hpp"
#include <iostream>
#include <thread>
#include <chrono>

int main() {
    std::cout << "Basic CAN Example" << std::endl;
    
    // Configure CAN client for virtual CAN interface
    can_core::CANClient::Config config;
    config.socket_config.interface_name = "vcan0";  // Use virtual CAN for testing
    config.enable_mirror = true;  // Enable message mirroring for polling
    
    can_core::CANClient client(config);
    
    // Initialize the client
    if (!client.initialize()) {
        std::cerr << "Failed to initialize CAN client" << std::endl;
        return 1;
    }
    
    // Register message handlers
    auto motor_handler = [](const can_core::message_types::MotorStatus& msg) {
        std::cout << "Motor " << static_cast<int>(msg.motor_id) 
                  << ": " << msg.velocity_rpm << " RPM, "
                  << msg.current_amps << " A, "
                  << msg.temperature_celsius << " °C" << std::endl;
    };
    
    auto encoder_handler = [](const can_core::message_types::EncoderData& msg) {
        std::cout << "Encoder " << static_cast<int>(msg.encoder_id)
                  << ": " << msg.position_degrees << " degrees, "
                  << msg.velocity_rpm << " RPM" << std::endl;
    };
    
    uint32_t motor_handler_id = client.register_handler<can_core::message_types::MotorStatus>(motor_handler);
    uint32_t encoder_handler_id = client.register_handler<can_core::message_types::EncoderData>(encoder_handler);
    
    // Start CAN communication
    if (!client.start()) {
        std::cerr << "Failed to start CAN client" << std::endl;
        return 1;
    }
    
    std::cout << "CAN client started. Sending test messages..." << std::endl;
    
    // Send some test messages
    for (int i = 0; i < 10; ++i) {
        // Create a test motor status message
        can_core::message_types::MotorStatus motor_msg;
        motor_msg.motor_id = 1;
        motor_msg.enabled = true;
        motor_msg.velocity_rpm = 1000.0f + i * 100.0f;
        motor_msg.current_amps = 5.0f + i * 0.5f;
        motor_msg.temperature_celsius = 25.0f + i * 2.0f;
        motor_msg.control_mode = can_core::message_types::MotorStatus::ControlMode::VELOCITY;
        
        // Send the message
        if (client.send_message(motor_msg)) {
            std::cout << "Sent motor status message " << i + 1 << std::endl;
        } else {
            std::cerr << "Failed to send motor status message " << i + 1 << std::endl;
        }
        
        // Create a test encoder message
        can_core::message_types::EncoderData encoder_msg;
        encoder_msg.encoder_id = 1;
        encoder_msg.position_degrees = i * 36.0f;  // 36 degrees per iteration
        encoder_msg.velocity_rpm = 500.0f + i * 50.0f;
        encoder_msg.valid = true;
        encoder_msg.encoder_type = can_core::message_types::EncoderData::EncoderType::OPTICAL;
        
        // Send the encoder message
        if (client.send_message(encoder_msg)) {
            std::cout << "Sent encoder data message " << i + 1 << std::endl;
        } else {
            std::cerr << "Failed to send encoder data message " << i + 1 << std::endl;
        }
        
        // Wait a bit between messages
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    
    // Demonstrate polling interface (using mirror)
    std::cout << "\nDemonstrating polling interface..." << std::endl;
    
    // Wait for messages to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Check if we have received motor status
    if (client.has_message<can_core::message_types::MotorStatus>()) {
        auto latest_motor = client.get_latest_message<can_core::message_types::MotorStatus>();
        if (latest_motor) {
            std::cout << "Latest motor status: " << latest_motor->velocity_rpm << " RPM" << std::endl;
        }
    }
    
    // Check if we have received encoder data
    if (client.has_message<can_core::message_types::EncoderData>()) {
        auto latest_encoder = client.get_latest_message<can_core::message_types::EncoderData>();
        if (latest_encoder) {
            std::cout << "Latest encoder position: " << latest_encoder->position_degrees << " degrees" << std::endl;
        }
    }
    
    // Show statistics
    auto stats = client.get_statistics();
    std::cout << "\nStatistics:" << std::endl;
    std::cout << "  Frames received: " << stats.frames_received << std::endl;
    std::cout << "  Frames sent: " << stats.frames_sent << std::endl;
    std::cout << "  Frames decoded: " << stats.frames_decoded << std::endl;
    std::cout << "  Decode errors: " << stats.decode_errors << std::endl;
    
    // Cleanup
    client.remove_handler(motor_handler_id);
    client.remove_handler(encoder_handler_id);
    client.stop();
    
    std::cout << "Example completed successfully!" << std::endl;
    return 0;
}