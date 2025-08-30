#pragma once

#include <cstdint>
#include <chrono>

namespace can_core {
namespace message_types {

/**
 * Encoder data message
 * Generated from DBC file: sensors.dbc
 */
struct EncoderData {
    // Encoder identification
    uint8_t encoder_id = 0;
    
    // Position data
    int32_t raw_position = 0;         // Raw encoder counts
    float position_radians = 0.0f;    // Position in radians
    float position_degrees = 0.0f;    // Position in degrees
    float position_revolutions = 0.0f; // Position in revolutions
    
    // Velocity data
    int32_t raw_velocity = 0;         // Raw velocity counts/sec
    float velocity_rad_per_sec = 0.0f; // Velocity in rad/s
    float velocity_rpm = 0.0f;        // Velocity in RPM
    
    // Status flags
    bool valid = true;
    bool index_found = false;
    bool direction_forward = true;
    
    // Quality metrics
    uint8_t signal_strength = 255;    // Signal strength (0-255)
    float noise_level = 0.0f;         // Noise level
    
    // Error flags
    struct ErrorFlags {
        bool position_error = false;
        bool velocity_error = false;
        bool communication_error = false;
        bool calibration_error = false;
        bool hardware_fault = false;
    } errors;
    
    // Encoder configuration
    enum class EncoderType : uint8_t {
        INCREMENTAL = 0,
        ABSOLUTE = 1,
        MAGNETIC = 2,
        OPTICAL = 3
    };
    EncoderType encoder_type = EncoderType::INCREMENTAL;
    
    uint32_t counts_per_revolution = 4096; // Encoder resolution
    
    // Timestamp
    std::chrono::steady_clock::time_point timestamp;
    
    // Default constructor
    EncoderData() : timestamp(std::chrono::steady_clock::now()) {}
    
    // Equality operator
    bool operator==(const EncoderData& other) const {
        return encoder_id == other.encoder_id &&
               raw_position == other.raw_position &&
               position_radians == other.position_radians &&
               position_degrees == other.position_degrees &&
               position_revolutions == other.position_revolutions &&
               raw_velocity == other.raw_velocity &&
               velocity_rad_per_sec == other.velocity_rad_per_sec &&
               velocity_rpm == other.velocity_rpm &&
               valid == other.valid &&
               index_found == other.index_found &&
               direction_forward == other.direction_forward &&
               signal_strength == other.signal_strength &&
               encoder_type == other.encoder_type &&
               counts_per_revolution == other.counts_per_revolution;
    }
    
    bool operator!=(const EncoderData& other) const {
        return !(*this == other);
    }
};

} // namespace message_types
} // namespace can_core