#pragma once

#include <cstdint>
#include <chrono>

namespace can_core {
namespace message_types {

/**
 * Motor status message
 * Generated from DBC file: motor_controller.dbc
 */
struct MotorStatus {
    // Motor identification
    uint8_t motor_id = 0;
    
    // Status flags
    bool enabled = false;
    bool fault = false;
    bool warning = false;
    bool brake_engaged = false;
    
    // Motion data
    float velocity_rpm = 0.0f;        // Motor velocity in RPM
    float current_amps = 0.0f;        // Motor current in Amps
    float voltage_volts = 0.0f;       // Motor voltage in Volts
    float temperature_celsius = 0.0f; // Motor temperature in Celsius
    
    // Position data
    int32_t position_counts = 0;      // Encoder position in counts
    float position_degrees = 0.0f;    // Position in degrees
    
    // Control mode
    enum class ControlMode : uint8_t {
        DISABLED = 0,
        PERCENT_OUTPUT = 1,
        VELOCITY = 2,
        POSITION = 3,
        CURRENT = 4
    };
    ControlMode control_mode = ControlMode::DISABLED;
    
    // Fault codes
    struct FaultFlags {
        bool over_current = false;
        bool over_temperature = false;
        bool under_voltage = false;
        bool over_voltage = false;
        bool sensor_fault = false;
        bool communication_fault = false;
    } faults;
    
    // Timestamp
    std::chrono::steady_clock::time_point timestamp;
    
    // Default constructor
    MotorStatus() : timestamp(std::chrono::steady_clock::now()) {}
    
    // Equality operator
    bool operator==(const MotorStatus& other) const {
        return motor_id == other.motor_id &&
               enabled == other.enabled &&
               fault == other.fault &&
               warning == other.warning &&
               brake_engaged == other.brake_engaged &&
               velocity_rpm == other.velocity_rpm &&
               current_amps == other.current_amps &&
               voltage_volts == other.voltage_volts &&
               temperature_celsius == other.temperature_celsius &&
               position_counts == other.position_counts &&
               position_degrees == other.position_degrees &&
               control_mode == other.control_mode;
    }
    
    bool operator!=(const MotorStatus& other) const {
        return !(*this == other);
    }
};

} // namespace message_types
} // namespace can_core