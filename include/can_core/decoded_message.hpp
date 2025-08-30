#pragma once

#include <variant>
#include <cstdint>
#include <chrono>
#include <optional>
#include <linux/can.h>

// Include generated message types
#include "message_types/motor_status.hpp"
#include "message_types/encoder_data.hpp"
#include "message_types/system_health.hpp"

namespace can_core {

/**
 * Variant type containing all possible decoded CAN messages
 * This will be populated by the code generator from DBC files
 */
using DecodedMessage = std::variant<
    message_types::MotorStatus,
    message_types::EncoderData,
    message_types::SystemHealth
    // Additional types added by codegen
>;

/**
 * Raw CAN frame wrapper with metadata
 */
struct CANFrame {
    struct can_frame frame;
    std::chrono::steady_clock::time_point timestamp;
    std::string interface_name;
    
    CANFrame() = default;
    CANFrame(const struct can_frame& f, const std::string& iface = "")
        : frame(f), timestamp(std::chrono::steady_clock::now()), interface_name(iface) {}
};

/**
 * Message processing result
 */
enum class DecodeResult {
    SUCCESS,
    UNKNOWN_ID,
    INVALID_DATA,
    PROTOCOL_ERROR
};

} // namespace can_core