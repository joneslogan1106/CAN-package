#include "can_protocols/ctre_protocol.hpp"
#include <iostream>
#include <cstring>

namespace can_protocols {

CTREProtocol::CTREProtocol() = default;

std::string CTREProtocol::get_protocol_name() const {
    return "CTRE";
}

std::vector<uint32_t> CTREProtocol::get_handled_ids() const {
    std::vector<uint32_t> ids;
    
    // Add CTRE status frame IDs for configured devices
    for (uint8_t device_id : config_.device_ids) {
        if (config_.enable_status_frames) {
            ids.push_back(STATUS_1_GENERAL | device_id);
            ids.push_back(STATUS_2_FEEDBACK | device_id);
            ids.push_back(STATUS_3_QUADRATURE | device_id);
            ids.push_back(STATUS_4_AINTEMPVBAT | device_id);
        }
        
        if (config_.enable_control_frames) {
            ids.push_back(CONTROL_1_GENERAL | device_id);
            ids.push_back(CONTROL_3_GENERAL | device_id);
        }
    }
    
    return ids;
}

bool CTREProtocol::handles_id(uint32_t can_id) const {
    return is_ctre_id(can_id);
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_frame(
    const can_core::CANFrame& frame, 
    can_core::DecodeResult& result) const {
    
    uint32_t can_id = frame.frame.can_id & CAN_EFF_MASK;
    
    if (!is_ctre_id(can_id)) {
        result = can_core::DecodeResult::UNKNOWN_ID;
        return std::nullopt;
    }
    
    uint32_t api_id = get_api_id(can_id);
    
    try {
        switch (api_id & 0xFFFFFFC0) { // Mask device ID bits
            case STATUS_1_GENERAL:
                result = can_core::DecodeResult::SUCCESS;
                return decode_status_1(frame);
                
            case STATUS_2_FEEDBACK:
                result = can_core::DecodeResult::SUCCESS;
                return decode_status_2(frame);
                
            case STATUS_3_QUADRATURE:
                result = can_core::DecodeResult::SUCCESS;
                return decode_status_3(frame);
                
            case CONTROL_1_GENERAL:
                result = can_core::DecodeResult::SUCCESS;
                return decode_control_frame(frame);
                
            default:
                // Try generic status frame decoder
                result = can_core::DecodeResult::SUCCESS;
                return decode_status_frame(frame);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error decoding CTRE frame: " << e.what() << std::endl;
        result = can_core::DecodeResult::PROTOCOL_ERROR;
        return std::nullopt;
    }
}

can_core::DecodeResult CTREProtocol::encode_message(
    const can_core::DecodedMessage& message, 
    struct can_frame& frame) const {
    
    // Basic CTRE encoding for motor status messages
    std::visit([&frame](const auto& msg) {
        using T = std::decay_t<decltype(msg)>;
        
        if constexpr (std::is_same_v<T, can_core::message_types::MotorStatus>) {
            // Encode as CTRE control frame
            frame.can_id = CONTROL_1_GENERAL | msg.motor_id;
            frame.can_dlc = 8;
            
            // CTRE control frame format (simplified)
            int16_t throttle = static_cast<int16_t>(msg.velocity_rpm / 10.0f); // Scale RPM
            std::memcpy(&frame.data[0], &throttle, sizeof(int16_t));
            
            frame.data[2] = msg.enabled ? 1 : 0;
            frame.data[3] = static_cast<uint8_t>(msg.control_mode);
            frame.data[4] = 0; // Reserved
            frame.data[5] = 0; // Reserved
            frame.data[6] = 0; // Reserved
            frame.data[7] = 0; // Reserved
        }
    }, message);
    
    return can_core::DecodeResult::SUCCESS;
}

bool CTREProtocol::validate_message(const can_core::DecodedMessage& message) const {
    return std::visit([](const auto& msg) -> bool {
        using T = std::decay_t<decltype(msg)>;
        return std::is_same_v<T, can_core::message_types::MotorStatus>;
    }, message);
}

std::map<std::string, std::string> CTREProtocol::get_protocol_info() const {
    return {
        {"protocol_name", "CTRE"},
        {"version", "1.0"},
        {"description", "CTRE Phoenix motor controller protocol"},
        {"device_count", std::to_string(config_.device_ids.size())},
        {"status_frames_enabled", config_.enable_status_frames ? "true" : "false"},
        {"control_frames_enabled", config_.enable_control_frames ? "true" : "false"}
    };
}

bool CTREProtocol::initialize() {
    std::cout << "CTRE protocol initialized for " << config_.device_ids.size() << " devices" << std::endl;
    return true;
}

void CTREProtocol::shutdown() {
    std::cout << "CTRE protocol shutdown" << std::endl;
}

bool CTREProtocol::is_ctre_id(uint32_t can_id) const {
    // CTRE uses extended 29-bit IDs with specific patterns
    if (!(can_id & CAN_EFF_FLAG)) {
        return false; // CTRE uses extended IDs
    }
    
    // Check for CTRE manufacturer ID pattern (0x02040000 base)
    return (can_id & 0xFFFF0000) == 0x02040000;
}

uint8_t CTREProtocol::extract_device_id(uint32_t can_id) const {
    return static_cast<uint8_t>(can_id & 0x3F); // Lower 6 bits
}

CTREProtocol::DeviceType CTREProtocol::get_device_type(uint32_t can_id) const {
    uint8_t type_bits = static_cast<uint8_t>((can_id >> 6) & 0xFF);
    return static_cast<DeviceType>(type_bits);
}

uint32_t CTREProtocol::get_api_id(uint32_t can_id) const {
    return can_id & 0xFFFFFFC0; // Mask out device ID
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_status_frame(const can_core::CANFrame& frame) const {
    can_core::message_types::MotorStatus msg;
    msg.motor_id = extract_device_id(frame.frame.can_id);
    
    // Generic status frame decoding
    if (frame.frame.can_dlc >= 8) {
        // Extract basic motor data (format varies by status frame type)
        int16_t velocity_raw;
        std::memcpy(&velocity_raw, &frame.frame.data[0], sizeof(int16_t));
        msg.velocity_rpm = static_cast<float>(velocity_raw) * 10.0f; // Scale factor
        
        int16_t current_raw;
        std::memcpy(&current_raw, &frame.frame.data[2], sizeof(int16_t));
        msg.current_amps = static_cast<float>(current_raw) / 1000.0f; // mA to A
        
        msg.enabled = (frame.frame.data[4] & 0x01) != 0;
        msg.fault = (frame.frame.data[4] & 0x02) != 0;
    }
    
    return msg;
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_control_frame(const can_core::CANFrame& frame) const {
    can_core::message_types::MotorStatus msg;
    msg.motor_id = extract_device_id(frame.frame.can_id);
    
    // Control frame typically contains command data
    if (frame.frame.can_dlc >= 8) {
        int16_t throttle;
        std::memcpy(&throttle, &frame.frame.data[0], sizeof(int16_t));
        msg.velocity_rpm = static_cast<float>(throttle) * 10.0f;
        
        msg.enabled = frame.frame.data[2] != 0;
        msg.control_mode = static_cast<can_core::message_types::MotorStatus::ControlMode>(frame.frame.data[3]);
    }
    
    return msg;
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_status_1(const can_core::CANFrame& frame) const {
    // Status 1: General status (applied throttle, fault flags, limit switch states)
    can_core::message_types::MotorStatus msg;
    msg.motor_id = extract_device_id(frame.frame.can_id);
    
    if (frame.frame.can_dlc >= 8) {
        // Applied throttle (bytes 0-1)
        int16_t applied_throttle;
        std::memcpy(&applied_throttle, &frame.frame.data[0], sizeof(int16_t));
        msg.velocity_rpm = static_cast<float>(applied_throttle) / 1023.0f * 100.0f; // Normalize to percentage
        
        // Fault flags (byte 2)
        uint8_t faults = frame.frame.data[2];
        msg.faults.over_current = (faults & 0x01) != 0;
        msg.faults.over_temperature = (faults & 0x02) != 0;
        msg.faults.under_voltage = (faults & 0x04) != 0;
        msg.faults.sensor_fault = (faults & 0x08) != 0;
        
        // Limit switches and other flags (byte 3)
        uint8_t flags = frame.frame.data[3];
        msg.enabled = (flags & 0x01) != 0;
        msg.brake_engaged = (flags & 0x02) != 0;
    }
    
    return msg;
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_status_2(const can_core::CANFrame& frame) const {
    // Status 2: Feedback (selected sensor position and velocity)
    can_core::message_types::EncoderData msg;
    msg.encoder_id = extract_device_id(frame.frame.can_id);
    
    if (frame.frame.can_dlc >= 8) {
        // Selected sensor position (bytes 0-3)
        std::memcpy(&msg.raw_position, &frame.frame.data[0], sizeof(int32_t));
        msg.position_degrees = static_cast<float>(msg.raw_position) / 4096.0f * 360.0f; // Assuming 4096 CPR
        
        // Selected sensor velocity (bytes 4-5)
        int16_t velocity_raw;
        std::memcpy(&velocity_raw, &frame.frame.data[4], sizeof(int16_t));
        msg.velocity_rpm = static_cast<float>(velocity_raw) * 600.0f / 4096.0f; // Convert to RPM
        
        msg.valid = true;
        msg.encoder_type = can_core::message_types::EncoderData::EncoderType::MAGNETIC;
    }
    
    return msg;
}

std::optional<can_core::DecodedMessage> CTREProtocol::decode_status_3(const can_core::CANFrame& frame) const {
    // Status 3: Quadrature encoder data
    can_core::message_types::EncoderData msg;
    msg.encoder_id = extract_device_id(frame.frame.can_id);
    
    if (frame.frame.can_dlc >= 8) {
        // Quadrature position (bytes 0-3)
        std::memcpy(&msg.raw_position, &frame.frame.data[0], sizeof(int32_t));
        msg.position_degrees = static_cast<float>(msg.raw_position) / 4096.0f * 360.0f;
        
        // Quadrature velocity (bytes 4-5)
        int16_t velocity_raw;
        std::memcpy(&velocity_raw, &frame.frame.data[4], sizeof(int16_t));
        msg.velocity_rpm = static_cast<float>(velocity_raw) * 600.0f / 4096.0f;
        
        msg.valid = true;
        msg.encoder_type = can_core::message_types::EncoderData::EncoderType::INCREMENTAL;
    }
    
    return msg;
}

// Factory implementation
std::unique_ptr<can_core::ICProtocol> CTREProtocolFactory::create_protocol() const {
    return std::make_unique<CTREProtocol>();
}

std::string CTREProtocolFactory::get_protocol_type() const {
    return "CTRE";
}

} // namespace can_protocols