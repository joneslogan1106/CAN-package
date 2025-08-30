#pragma once

#include "can_router.hpp"
#include "can_mirror.hpp"
#include <memory>
#include <string>

namespace can_core {

/**
 * High-level CAN client interface
 * Provides a simplified API for CAN communication suitable for integration
 * with frameworks like ros2_control or standalone applications
 */
class CANClient {
public:
    /**
     * Client configuration structure
     */
    struct Config {
        SocketConfig socket_config;
        bool enable_mirror = false;
        bool auto_start = true;
        std::string config_file_path;
        
        // Default constructor
        Config() = default;
    };

    CANClient();
    explicit CANClient(const Config& config);
    ~CANClient();

    // Non-copyable, movable
    CANClient(const CANClient&) = delete;
    CANClient& operator=(const CANClient&) = delete;
    CANClient(CANClient&&) noexcept;
    CANClient& operator=(CANClient&&) noexcept;

    /**
     * Initialize the client and load configuration
     * @return true on successful initialization
     */
    bool initialize();

    /**
     * Start CAN communication
     * @return true if started successfully
     */
    bool start();

    /**
     * Stop CAN communication
     */
    void stop();

    /**
     * Check if client is running
     * @return true if actively processing CAN messages
     */
    bool is_running() const;

    /**
     * Register a message handler for specific message types
     * @param handler Callback function for decoded messages
     * @return Handler ID for later removal
     */
    template<typename MessageType>
    uint32_t register_handler(std::function<void(const MessageType&)> handler);

    /**
     * Register a generic message handler for all message types
     * @param handler Callback function for any decoded message
     * @return Handler ID for later removal
     */
    uint32_t register_message_handler(MessageHandler handler);

    /**
     * Remove a message handler
     * @param handler_id ID returned from register_handler
     * @return true if handler was removed
     */
    bool remove_handler(uint32_t handler_id);

    /**
     * Send a structured message
     * @param message Message to send
     * @return true on successful transmission
     */
    bool send_message(const DecodedMessage& message);

    /**
     * Send a raw CAN frame
     * @param frame CAN frame to send
     * @return true on successful transmission
     */
    bool send_frame(const struct can_frame& frame);

    /**
     * Get the latest value of a specific message type (requires mirror)
     * @return Optional containing the latest message, or nullopt if not available
     */
    template<typename MessageType>
    std::optional<MessageType> get_latest_message() const;

    /**
     * Check if a specific message type has been received (requires mirror)
     * @return true if message type has been seen
     */
    template<typename MessageType>
    bool has_message() const;

    /**
     * Get communication statistics
     * @return Statistics structure with frame counts and error rates
     */
    CANRouter::Statistics get_statistics() const;

    /**
     * Reset statistics counters
     */
    void reset_statistics();

    /**
     * Load protocol configuration from YAML file
     * @param config_path Path to configuration file
     * @return true on successful load
     */
    bool load_config(const std::string& config_path);

    /**
     * Get access to the underlying router (advanced usage)
     * @return Reference to the CAN router
     */
    CANRouter& get_router() { return *router_; }
    const CANRouter& get_router() const { return *router_; }

    /**
     * Get access to the message mirror (if enabled)
     * @return Pointer to mirror, or nullptr if not enabled
     */
    CANMirror* get_mirror() { return mirror_.get(); }
    const CANMirror* get_mirror() const { return mirror_.get(); }

private:
    Config config_;
    std::unique_ptr<CANRouter> router_;
    std::unique_ptr<CANMirror> mirror_;
    bool initialized_ = false;

    bool load_protocols_from_config();
    void setup_default_protocols();
};

// Template implementations
template<typename MessageType>
uint32_t CANClient::register_handler(std::function<void(const MessageType&)> handler) {
    auto wrapper = [handler](const DecodedMessage& msg, const std::string&) {
        if (std::holds_alternative<MessageType>(msg)) {
            handler(std::get<MessageType>(msg));
        }
    };
    return router_->register_message_handler(wrapper);
}

template<typename MessageType>
std::optional<MessageType> CANClient::get_latest_message() const {
    if (!mirror_) {
        return std::nullopt;
    }
    return mirror_->get_latest_message<MessageType>();
}

template<typename MessageType>
bool CANClient::has_message() const {
    if (!mirror_) {
        return false;
    }
    return mirror_->has_message<MessageType>();
}

} // namespace can_core