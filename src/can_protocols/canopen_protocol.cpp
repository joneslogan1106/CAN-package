#include "can_protocols/canopen_protocol.hpp"
#include <iostream>

namespace can_protocols {

CANopenProtocol::CANopenProtocol() = default;

std::string CANopenProtocol::get_protocol_name() const {
    return "CANopen";
}

std::vector<uint32_t> CANopenProtocol::get_handled_ids() const {
    std::vector<uint32_t> ids;
    
    // Add standard CANopen IDs based on configuration
    if (config_.enable_nmt) {
        ids.push_back(NMT_FUNCTION_CODE);
    }
    
    if (config_.enable_pdo) {
        // PDO IDs for this node
        ids.push_back(PDO1_TX_FUNCTION_CODE + config_.node_id);
        ids.push_back(PDO1_RX_FUNCTION_CODE + config_.node_id);
        ids.push_back(PDO2_TX_FUNCTION_CODE + config_.node_id);
        ids.push_back(PDO2_RX_FUNCTION_CODE + config_.node_id);
    }
    
    if (config_.enable_sdo) {
        // SDO IDs for this node
        ids.push_back(SDO_TX_FUNCTION_CODE + config_.node_id);
        ids.push_back(SDO_RX_FUNCTION_CODE + config_.node_id);
    }
    
    if (config_.enable_heartbeat) {
        ids.push_back(HEARTBEAT_FUNCTION_CODE + config_.node_id);
    }
    
    return ids;
}

bool CANopenProtocol::handles_id(uint32_t can_id) const {
    return is_canopen_id(can_id);
}

std::optional<can_core::DecodedMessage> CANopenProtocol::decode_frame(
    const can_core::CANFrame& frame, 
    can_core::DecodeResult& result) const {
    
    uint32_t can_id = frame.frame.can_id & CAN_EFF_MASK;
    
    if (!is_canopen_id(can_id)) {
        result = can_core::DecodeResult::UNKNOWN_ID;
        return std::nullopt;
    }
    
    uint32_t function_code = get_function_code(can_id);
    
    try {
        switch (function_code & 0x780) { // Mask to get function code group
            case PDO1_TX_FUNCTION_CODE:
            case PDO2_TX_FUNCTION_CODE:
            case PDO3_TX_FUNCTION_CODE:
            case PDO4_TX_FUNCTION_CODE:
                result = can_core::DecodeResult::SUCCESS;
                return decode_pdo(frame);
                
            case SDO_TX_FUNCTION_CODE:
            case SDO_RX_FUNCTION_CODE:
                result = can_core::DecodeResult::SUCCESS;
                return decode_sdo(frame);
                
            case HEARTBEAT_FUNCTION_CODE:
                result = can_core::DecodeResult::SUCCESS;
                return decode_heartbeat(frame);
                
            case NMT_FUNCTION_CODE:
                result = can_core::DecodeResult::SUCCESS;
                return decode_nmt(frame);
                
            default:
                result = can_core::DecodeResult::UNKNOWN_ID;
                return std::nullopt;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error decoding CANopen frame: " << e.what() << std::endl;
        result = can_core::DecodeResult::PROTOCOL_ERROR;
        return std::nullopt;
    }
}

can_core::DecodeResult CANopenProtocol::encode_message(
    [[maybe_unused]] const can_core::DecodedMessage& message, 
    [[maybe_unused]] struct can_frame& frame) const {
    
    // Basic CANopen encoding - placeholder implementation
    // In a real implementation, this would encode specific CANopen message types
    
    return can_core::DecodeResult::PROTOCOL_ERROR; // Not implemented yet
}

bool CANopenProtocol::validate_message([[maybe_unused]] const can_core::DecodedMessage& message) const {
    // CANopen doesn't directly handle the internal message types
    // This would be implemented for CANopen-specific message types
    return false;
}

std::map<std::string, std::string> CANopenProtocol::get_protocol_info() const {
    return {
        {"protocol_name", "CANopen"},
        {"version", "1.0"},
        {"description", "CANopen protocol implementation"},
        {"node_id", std::to_string(config_.node_id)},
        {"pdo_enabled", config_.enable_pdo ? "true" : "false"},
        {"sdo_enabled", config_.enable_sdo ? "true" : "false"},
        {"nmt_enabled", config_.enable_nmt ? "true" : "false"},
        {"heartbeat_enabled", config_.enable_heartbeat ? "true" : "false"}
    };
}

bool CANopenProtocol::initialize() {
    std::cout << "CANopen protocol initialized for node " << static_cast<int>(config_.node_id) << std::endl;
    return true;
}

void CANopenProtocol::shutdown() {
    std::cout << "CANopen protocol shutdown" << std::endl;
}

bool CANopenProtocol::is_canopen_id(uint32_t can_id) const {
    uint32_t function_code = get_function_code(can_id);
    [[maybe_unused]] uint8_t node_id = extract_node_id(can_id);
    
    // Check if it's a valid CANopen function code
    switch (function_code & 0x780) {
        case NMT_FUNCTION_CODE:
        case SYNC_FUNCTION_CODE:  // Also handles EMCY (same value)
        case PDO1_TX_FUNCTION_CODE:
        case PDO1_RX_FUNCTION_CODE:
        case PDO2_TX_FUNCTION_CODE:
        case PDO2_RX_FUNCTION_CODE:
        case PDO3_TX_FUNCTION_CODE:
        case PDO3_RX_FUNCTION_CODE:
        case PDO4_TX_FUNCTION_CODE:
        case PDO4_RX_FUNCTION_CODE:
        case SDO_TX_FUNCTION_CODE:
        case SDO_RX_FUNCTION_CODE:
        case HEARTBEAT_FUNCTION_CODE:
            return true;
        default:
            return false;
    }
}

uint8_t CANopenProtocol::extract_node_id(uint32_t can_id) const {
    return static_cast<uint8_t>(can_id & 0x7F);
}

uint32_t CANopenProtocol::get_function_code(uint32_t can_id) const {
    return can_id & 0x780;
}

std::optional<can_core::DecodedMessage> CANopenProtocol::decode_pdo(const can_core::CANFrame& frame) const {
    // Placeholder PDO decoding - would decode to appropriate message type
    can_core::message_types::SystemHealth msg;
    msg.node_id = extract_node_id(frame.frame.can_id);
    msg.system_state = can_core::message_types::SystemHealth::SystemState::OPERATIONAL;
    return msg;
}

std::optional<can_core::DecodedMessage> CANopenProtocol::decode_sdo(const can_core::CANFrame& frame) const {
    // Placeholder SDO decoding
    can_core::message_types::SystemHealth msg;
    msg.node_id = extract_node_id(frame.frame.can_id);
    return msg;
}

std::optional<can_core::DecodedMessage> CANopenProtocol::decode_nmt(const can_core::CANFrame& frame) const {
    // Placeholder NMT decoding
    can_core::message_types::SystemHealth msg;
    msg.node_id = extract_node_id(frame.frame.can_id);
    return msg;
}

std::optional<can_core::DecodedMessage> CANopenProtocol::decode_heartbeat(const can_core::CANFrame& frame) const {
    // Decode CANopen heartbeat
    can_core::message_types::SystemHealth msg;
    msg.node_id = extract_node_id(frame.frame.can_id);
    
    if (frame.frame.can_dlc >= 1) {
        // CANopen heartbeat contains node state
        uint8_t state = frame.frame.data[0];
        switch (state) {
            case 0x00:
                msg.system_state = can_core::message_types::SystemHealth::SystemState::INITIALIZING;
                break;
            case 0x04:
                msg.system_state = can_core::message_types::SystemHealth::SystemState::SHUTDOWN;
                break;
            case 0x05:
                msg.system_state = can_core::message_types::SystemHealth::SystemState::OPERATIONAL;
                break;
            case 0x7F:
                msg.system_state = can_core::message_types::SystemHealth::SystemState::INITIALIZING;
                break;
            default:
                msg.system_state = can_core::message_types::SystemHealth::SystemState::ERROR;
                break;
        }
    }
    
    return msg;
}

// Factory implementation
std::unique_ptr<can_core::ICProtocol> CANopenProtocolFactory::create_protocol() const {
    return std::make_unique<CANopenProtocol>();
}

std::string CANopenProtocolFactory::get_protocol_type() const {
    return "CANopen";
}

} // namespace can_protocols