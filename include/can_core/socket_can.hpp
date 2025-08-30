#pragma once

#include "socket_config.hpp"
#include "decoded_message.hpp"
#include <functional>
#include <memory>

namespace can_core {

/**
 * Low-level SocketCAN interface wrapper
 * Handles socket creation, binding, and I/O operations
 */
class SocketCAN {
public:
    using FrameCallback = std::function<void(const CANFrame&)>;
    using ErrorCallback = std::function<void(const std::string&)>;

    explicit SocketCAN(const SocketConfig& config);
    ~SocketCAN();

    // Non-copyable, movable
    SocketCAN(const SocketCAN&) = delete;
    SocketCAN& operator=(const SocketCAN&) = delete;
    SocketCAN(SocketCAN&&) noexcept;
    SocketCAN& operator=(SocketCAN&&) noexcept;

    /**
     * Initialize and bind the CAN socket
     * @return true on success, false on failure
     */
    bool initialize();

    /**
     * Send a CAN frame
     * @param frame The CAN frame to send
     * @return true on success, false on failure
     */
    bool send_frame(const struct can_frame& frame);

    /**
     * Receive a CAN frame (blocking with timeout)
     * @param frame Output parameter for received frame
     * @return true if frame received, false on timeout or error
     */
    bool receive_frame(CANFrame& frame);

    /**
     * Get the socket file descriptor for use with epoll/select
     * @return Socket file descriptor, or -1 if not initialized
     */
    int get_socket_fd() const noexcept { return socket_fd_; }

    /**
     * Check if socket is properly initialized
     * @return true if socket is ready for I/O
     */
    bool is_initialized() const noexcept { return socket_fd_ >= 0; }

    /**
     * Close the socket and cleanup resources
     */
    void close();

    /**
     * Get the current configuration
     */
    const SocketConfig& get_config() const noexcept { return config_; }

private:
    SocketConfig config_;
    int socket_fd_ = -1;
    
    bool setup_socket_options();
    bool bind_to_interface();
};

} // namespace can_core