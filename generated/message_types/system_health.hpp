#pragma once

#include <cstdint>
#include <chrono>
#include <string>

namespace can_core {
namespace message_types {

/**
 * System health monitoring message
 * Generated from DBC file: system.dbc
 */
struct SystemHealth {
    // System identification
    uint8_t node_id = 0;
    
    // Overall system status
    enum class SystemState : uint8_t {
        INITIALIZING = 0,
        OPERATIONAL = 1,
        WARNING = 2,
        ERROR = 3,
        CRITICAL = 4,
        SHUTDOWN = 5
    };
    SystemState system_state = SystemState::INITIALIZING;
    
    // Resource utilization
    float cpu_usage_percent = 0.0f;      // CPU usage (0-100%)
    float memory_usage_percent = 0.0f;   // Memory usage (0-100%)
    float disk_usage_percent = 0.0f;     // Disk usage (0-100%)
    
    // Environmental data
    float temperature_celsius = 25.0f;   // System temperature
    float humidity_percent = 50.0f;      // Relative humidity
    float voltage_12v = 12.0f;          // 12V rail voltage
    float voltage_5v = 5.0f;            // 5V rail voltage
    float voltage_3v3 = 3.3f;           // 3.3V rail voltage
    
    // Network status
    uint32_t can_frames_received = 0;    // Total CAN frames received
    uint32_t can_frames_sent = 0;        // Total CAN frames sent
    uint32_t can_errors = 0;             // CAN error count
    float can_bus_load_percent = 0.0f;   // CAN bus utilization
    
    // Uptime and performance
    uint32_t uptime_seconds = 0;         // System uptime in seconds
    uint32_t loop_frequency_hz = 0;      // Main loop frequency
    float average_loop_time_ms = 0.0f;   // Average loop execution time
    
    // Error and warning flags
    struct StatusFlags {
        bool watchdog_active = true;
        bool emergency_stop = false;
        bool low_battery = false;
        bool high_temperature = false;
        bool communication_timeout = false;
        bool sensor_fault = false;
        bool actuator_fault = false;
        bool configuration_error = false;
    } flags;
    
    // Diagnostic counters
    uint32_t total_errors = 0;
    uint32_t total_warnings = 0;
    uint32_t reboot_count = 0;
    
    // Last error information
    uint16_t last_error_code = 0;
    std::chrono::steady_clock::time_point last_error_time;
    
    // Timestamp
    std::chrono::steady_clock::time_point timestamp;
    
    // Default constructor
    SystemHealth() : 
        last_error_time(std::chrono::steady_clock::now()),
        timestamp(std::chrono::steady_clock::now()) {}
    
    // Equality operator
    bool operator==(const SystemHealth& other) const {
        return node_id == other.node_id &&
               system_state == other.system_state &&
               cpu_usage_percent == other.cpu_usage_percent &&
               memory_usage_percent == other.memory_usage_percent &&
               disk_usage_percent == other.disk_usage_percent &&
               temperature_celsius == other.temperature_celsius &&
               humidity_percent == other.humidity_percent &&
               voltage_12v == other.voltage_12v &&
               voltage_5v == other.voltage_5v &&
               voltage_3v3 == other.voltage_3v3 &&
               can_frames_received == other.can_frames_received &&
               can_frames_sent == other.can_frames_sent &&
               can_errors == other.can_errors &&
               uptime_seconds == other.uptime_seconds &&
               loop_frequency_hz == other.loop_frequency_hz &&
               total_errors == other.total_errors &&
               total_warnings == other.total_warnings &&
               reboot_count == other.reboot_count &&
               last_error_code == other.last_error_code;
    }
    
    bool operator!=(const SystemHealth& other) const {
        return !(*this == other);
    }
};

} // namespace message_types
} // namespace can_core