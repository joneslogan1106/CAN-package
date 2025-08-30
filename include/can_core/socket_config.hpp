#pragma once

#include <string>
#include <chrono>

namespace can_core {

/**
 * Configuration structure for CAN socket setup
 */
struct SocketConfig {
    /// CAN interface name (e.g., "can0", "vcan0")
    std::string interface_name = "can0";
    
    /// Socket receive timeout
    std::chrono::milliseconds receive_timeout{1000};
    
    /// Enable loopback of own messages
    bool loopback = false;
    
    /// Receive own messages
    bool recv_own_msgs = false;
    
    /// Enable CAN FD support
    bool enable_canfd = false;
    
    /// Socket buffer size
    size_t socket_buffer_size = 65536;
    
    /// Enable timestamping
    bool enable_timestamps = true;
};

} // namespace can_core