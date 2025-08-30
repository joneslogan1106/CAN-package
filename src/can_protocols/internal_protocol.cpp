#include "can_protocols/internal_protocol.hpp"
#include <iostream>
#include <cstring>
#include <algorithm>

namespace can_protocols {

InternalProtocol::InternalProtocol() {
    // Initialize with default handled IDs
    config_.handled_ids = {
        SYSTEM_STATUS_ID,
        MOTOR_COMMAND_ID,
        SENSOR_DATA_ID,
        ERROR_REPORT_ID,
        HEARTBEAT_ID
    };
}

std::string InternalProtocol::get_protocol_name() const {
    return "Internal";
}

std::vector<uint32_t> InternalProtocol::get_handled_ids() const {
    return config_.handled_ids;
}

bool InternalProtocol::handles_id(uint32_t can_id) const {
    return is_internal_id(can_id);
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_frame(
    const can_core::CANFrame& frame, 
    can_core::DecodeResult& result) const {
    
    uint32_t can_id = frame.frame.can_id & CAN_EFF_MASK;
    
    if (!is_internal_id(can_id)) {
        result = can_core::DecodeResult::UNKNOWN_ID;
        return std::nullopt;
    }
    
    try {
        switch (can_id) {
            case SYSTEM_STATUS_ID:
                result = can_core::DecodeResult::SUCCESS;
                return decode_system_status(frame);
                
            case MOTOR_COMMAND_ID:
                result = can_core::DecodeResult::SUCCESS;
                return decode_motor_command(frame);
                
            case SENSOR_DATA_ID:
                result = can_core::DecodeResult::SUCCESS;
                return decode_sensor_data(frame);
                
            case ERROR_REPORT_ID:
                result = can_core::DecodeResult::SUCCESS;
                return decode_error_report(frame);
                
            case HEARTBEAT_ID:
                result = can_core::DecodeResult::SUCCESS;
                return decode_heartbeat(frame);
                
            default:
                result = can_core::DecodeResult::UNKNOWN_ID;
                return std::nullopt;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error decoding internal protocol frame: " << e.what() << std::endl;
        result = can_core::DecodeResult::PROTOCOL_ERROR;
        return std::nullopt;
    }
}

can_core::DecodeResult InternalProtocol::encode_message(
    const can_core::DecodedMessage& message, 
    struct can_frame& frame) const {
    
    // Basic encoding implementation
    std::visit([&frame](const auto& msg) {
        using T = std::decay_t<decltype(msg)>;
        
        if constexpr (std::is_same_v<T, can_core::message_types::MotorStatus>) {
            frame.can_id = MOTOR_COMMAND_ID;
            frame.can_dlc = 8;
            frame.data[0] = msg.motor_id;
            frame.data[1] = msg.enabled ? 1 : 0;
            std::memcpy(&frame.data[2], &msg.velocity_rpm, sizeof(float));
            frame.data[6] = static_cast<uint8_t>(msg.control_mode);
            frame.data[7] = 0; // Reserved
        } else if constexpr (std::is_same_v<T, can_core::message_types::EncoderData>) {
            frame.can_id = SENSOR_DATA_ID;
            frame.can_dlc = 8;
            frame.data[0] = msg.encoder_id;
            std::memcpy(&frame.data[1], &msg.position_degrees, sizeof(float));
            frame.data[5] = msg.valid ? 1 : 0;
            frame.data[6] = static_cast<uint8_t>(msg.encoder_type);
            frame.data[7] = 0; // Reserved
        } else if constexpr (std::is_same_v<T, can_core::message_types::SystemHealth>) {
            frame.can_id = SYSTEM_STATUS_ID;
            frame.can_dlc = 8;
            frame.data[0] = msg.node_id;
            frame.data[1] = static_cast<uint8_t>(msg.system_state);
            frame.data[2] = static_cast<uint8_t>(msg.cpu_usage_percent);
            frame.data[3] = static_cast<uint8_t>(msg.temperature_celsius);
            std::memcpy(&frame.data[4], &msg.uptime_seconds, sizeof(uint32_t));
        }
    }, message);
    
    return can_core::DecodeResult::SUCCESS;
}

bool InternalProtocol::validate_message(const can_core::DecodedMessage& message) const {
    // Basic validation - check if message type is supported
    return std::visit([](const auto& msg) -> bool {
        using T = std::decay_t<decltype(msg)>;
        return std::is_same_v<T, can_core::message_types::MotorStatus> ||
               std::is_same_v<T, can_core::message_types::EncoderData> ||
               std::is_same_v<T, can_core::message_types::SystemHealth>;
    }, message);
}

std::map<std::string, std::string> InternalProtocol::get_protocol_info() const {
    return {
        {"protocol_name", "Internal"},
        {"version", "1.0"},
        {"description", "Internal/Custom CAN protocol"},
        {"base_id", std::to_string(config_.base_id)},
        {"node_id", std::to_string(config_.node_id)}
    };
}

bool InternalProtocol::initialize() {
    std::cout << "Internal protocol initialized" << std::endl;
    return true;
}

void InternalProtocol::shutdown() {
    std::cout << "Internal protocol shutdown" << std::endl;
}

void InternalProtocol::add_handled_id(uint32_t can_id) {
    auto& ids = config_.handled_ids;
    if (std::find(ids.begin(), ids.end(), can_id) == ids.end()) {
        ids.push_back(can_id);
    }
}

void InternalProtocol::remove_handled_id(uint32_t can_id) {
    auto& ids = config_.handled_ids;
    ids.erase(std::remove(ids.begin(), ids.end(), can_id), ids.end());
}

bool InternalProtocol::is_internal_id(uint32_t can_id) const {
    const auto& ids = config_.handled_ids;
    return std::find(ids.begin(), ids.end(), can_id) != ids.end();
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_system_status(const can_core::CANFrame& frame) const {
    if (frame.frame.can_dlc < 8) {
        return std::nullopt;
    }
    
    can_core::message_types::SystemHealth msg;
    msg.node_id = frame.frame.data[0];
    msg.system_state = static_cast<can_core::message_types::SystemHealth::SystemState>(frame.frame.data[1]);
    msg.cpu_usage_percent = static_cast<float>(frame.frame.data[2]);
    msg.temperature_celsius = static_cast<float>(frame.frame.data[3]);
    std::memcpy(&msg.uptime_seconds, &frame.frame.data[4], sizeof(uint32_t));
    
    return msg;
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_motor_command(const can_core::CANFrame& frame) const {
    if (frame.frame.can_dlc < 8) {
        return std::nullopt;
    }
    
    can_core::message_types::MotorStatus msg;
    msg.motor_id = frame.frame.data[0];
    msg.enabled = frame.frame.data[1] != 0;
    std::memcpy(&msg.velocity_rpm, &frame.frame.data[2], sizeof(float));
    msg.control_mode = static_cast<can_core::message_types::MotorStatus::ControlMode>(frame.frame.data[6]);
    
    return msg;
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_sensor_data(const can_core::CANFrame& frame) const {
    if (frame.frame.can_dlc < 8) {
        return std::nullopt;
    }
    
    can_core::message_types::EncoderData msg;
    msg.encoder_id = frame.frame.data[0];
    std::memcpy(&msg.position_degrees, &frame.frame.data[1], sizeof(float));
    msg.valid = frame.frame.data[5] != 0;
    msg.encoder_type = static_cast<can_core::message_types::EncoderData::EncoderType>(frame.frame.data[6]);
    
    return msg;
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_error_report(const can_core::CANFrame& frame) const {
    // Placeholder implementation
    can_core::message_types::SystemHealth msg;
    msg.node_id = frame.frame.data[0];
    msg.system_state = can_core::message_types::SystemHealth::SystemState::ERROR;
    return msg;
}

std::optional<can_core::DecodedMessage> InternalProtocol::decode_heartbeat(const can_core::CANFrame& frame) const {
    // Placeholder implementation
    can_core::message_types::SystemHealth msg;
    msg.node_id = frame.frame.data[0];
    msg.system_state = can_core::message_types::SystemHealth::SystemState::OPERATIONAL;
    return msg;
}

// Factory implementation
std::unique_ptr<can_core::ICProtocol> InternalProtocolFactory::create_protocol() const {
    return std::make_unique<InternalProtocol>();
}

std::string InternalProtocolFactory::get_protocol_type() const {
    return "Internal";
}

} // namespace can_protocols