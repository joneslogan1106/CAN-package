#include "can_core/can_client.hpp"
#include <iostream>
#include <iomanip>
#include <signal.h>
#include <atomic>
#include <thread>

std::atomic<bool> running{true};

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    running.store(false);
}

void print_frame(const can_core::CANFrame& frame) {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::cout << std::put_time(std::localtime(&time_t), "%H:%M:%S");
    std::cout << "." << std::setfill('0') << std::setw(3) << ms.count();
    std::cout << " [" << frame.interface_name << "] ";
    std::cout << std::hex << std::uppercase << std::setfill('0');
    std::cout << std::setw(3) << (frame.frame.can_id & CAN_EFF_MASK);
    std::cout << " [" << std::dec << static_cast<int>(frame.frame.can_dlc) << "] ";
    
    for (int i = 0; i < frame.frame.can_dlc; ++i) {
        std::cout << std::hex << std::uppercase << std::setfill('0');
        std::cout << std::setw(2) << static_cast<int>(frame.frame.data[i]) << " ";
    }
    std::cout << std::dec << std::endl;
}

void print_decoded_message(const can_core::DecodedMessage& message, const std::string& protocol) {
    std::cout << "[DECODED:" << protocol << "] ";
    
    std::visit([](const auto& msg) {
        using T = std::decay_t<decltype(msg)>;
        if constexpr (std::is_same_v<T, can_core::message_types::MotorStatus>) {
            std::cout << "MotorStatus: ID=" << static_cast<int>(msg.motor_id)
                      << " RPM=" << msg.velocity_rpm
                      << " Current=" << msg.current_amps << "A"
                      << " Temp=" << msg.temperature_celsius << "°C";
        } else if constexpr (std::is_same_v<T, can_core::message_types::EncoderData>) {
            std::cout << "EncoderData: ID=" << static_cast<int>(msg.encoder_id)
                      << " Pos=" << msg.position_degrees << "°"
                      << " Vel=" << msg.velocity_rpm << "RPM";
        } else if constexpr (std::is_same_v<T, can_core::message_types::SystemHealth>) {
            std::cout << "SystemHealth: Node=" << static_cast<int>(msg.node_id)
                      << " State=" << static_cast<int>(msg.system_state)
                      << " CPU=" << msg.cpu_usage_percent << "%"
                      << " Temp=" << msg.temperature_celsius << "°C";
        }
    }, message);
    
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    // Setup signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::string interface = "can0";
    bool decode_messages = true;
    bool show_raw = true;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-i" || arg == "--interface") {
            if (i + 1 < argc) {
                interface = argv[++i];
            }
        } else if (arg == "--no-decode") {
            decode_messages = false;
        } else if (arg == "--no-raw") {
            show_raw = false;
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  -i, --interface <name>  CAN interface name (default: can0)\n"
                      << "  --no-decode            Don't decode messages\n"
                      << "  --no-raw               Don't show raw frames\n"
                      << "  -h, --help             Show this help\n";
            return 0;
        }
    }
    
    std::cout << "CAN Logger starting on interface: " << interface << std::endl;
    std::cout << "Press Ctrl+C to stop..." << std::endl;
    
    // Configure CAN client
    can_core::CANClient::Config config;
    config.socket_config.interface_name = interface;
    config.enable_mirror = false;
    
    can_core::CANClient client(config);
    
    if (!client.initialize()) {
        std::cerr << "Failed to initialize CAN client" << std::endl;
        return 1;
    }
    
    // Register handlers
    uint32_t raw_handler_id = 0;
    uint32_t msg_handler_id = 0;
    
    if (show_raw) {
        raw_handler_id = client.get_router().register_raw_frame_handler(print_frame);
    }
    
    if (decode_messages) {
        msg_handler_id = client.register_message_handler(print_decoded_message);
    }
    
    if (!client.start()) {
        std::cerr << "Failed to start CAN client" << std::endl;
        return 1;
    }
    
    // Main loop
    while (running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Cleanup
    if (show_raw && raw_handler_id != 0) {
        client.get_router().remove_raw_frame_handler(raw_handler_id);
    }
    
    if (decode_messages && msg_handler_id != 0) {
        client.remove_handler(msg_handler_id);
    }
    
    client.stop();
    
    std::cout << "CAN Logger stopped." << std::endl;
    return 0;
}