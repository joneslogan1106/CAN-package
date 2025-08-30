#pragma once

#include "ic_protocol.hpp"
#include "socket_can.hpp"
#include "epoll_event_loop.hpp"
#include <unordered_map>
#include <functional>
#include <mutex>
#include <atomic>

namespace can_core {

/**
 * Message handler callback type
 * @param message Decoded CAN message
 * @param protocol_name Name of the protocol that decoded the message
 */
using MessageHandler = std::function<void(const DecodedMessage&, const std::string&)>;

/**
 * Frame handler callback type for raw frame processing
 * @param frame Raw CAN frame with metadata
 */
using RawFrameHandler = std::function<void(const CANFrame&)>;

/**
 * Central CAN message router and dispatcher
 * Manages protocol registration, frame routing, and message callbacks
 */
class CANRouter {
public:
    CANRouter();
    ~CANRouter();

    // Non-copyable, non-movable
    CANRouter(const CANRouter&) = delete;
    CANRouter& operator=(const CANRouter&) = delete;
    CANRouter(CANRouter&&) = delete;
    CANRouter& operator=(CANRouter&&) = delete;

    /**
     * Initialize the router with socket configuration
     * @param config Socket configuration
     * @return true on successful initialization
     */
    bool initialize(const SocketConfig& config);

    /**
     * Register a protocol handler
     * @param protocol Unique pointer to protocol implementation
     * @return true on successful registration
     */
    bool register_protocol(std::unique_ptr<ICProtocol> protocol);

    /**
     * Unregister a protocol by name
     * @param protocol_name Name of protocol to remove
     * @return true if protocol was found and removed
     */
    bool unregister_protocol(const std::string& protocol_name);

    /**
     * Register a message handler for decoded messages
     * @param handler Callback function for processed messages
     * @return Handler ID for later removal
     */
    uint32_t register_message_handler(MessageHandler handler);

    /**
     * Register a raw frame handler for unprocessed frames
     * @param handler Callback function for raw frames
     * @return Handler ID for later removal
     */
    uint32_t register_raw_frame_handler(RawFrameHandler handler);

    /**
     * Remove a message handler
     * @param handler_id ID returned from register_message_handler
     * @return true if handler was found and removed
     */
    bool remove_message_handler(uint32_t handler_id);

    /**
     * Remove a raw frame handler
     * @param handler_id ID returned from register_raw_frame_handler
     * @return true if handler was found and removed
     */
    bool remove_raw_frame_handler(uint32_t handler_id);

    /**
     * Send a structured message (will be encoded by appropriate protocol)
     * @param message Message to send
     * @return true on successful transmission
     */
    bool send_message(const DecodedMessage& message);

    /**
     * Send a raw CAN frame
     * @param frame CAN frame to transmit
     * @return true on successful transmission
     */
    bool send_raw_frame(const struct can_frame& frame);

    /**
     * Start the router (begins processing incoming frames)
     * @return true if started successfully
     */
    bool start();

    /**
     * Stop the router and cleanup resources
     */
    void stop();

    /**
     * Check if router is currently running
     * @return true if processing frames
     */
    bool is_running() const noexcept { return running_.load(); }

    /**
     * Get statistics about processed frames
     */
    struct Statistics {
        uint64_t frames_received = 0;
        uint64_t frames_sent = 0;
        uint64_t frames_decoded = 0;
        uint64_t decode_errors = 0;
        uint64_t unknown_ids = 0;
    };

    Statistics get_statistics() const;

    /**
     * Reset statistics counters
     */
    void reset_statistics();

private:
    struct HandlerInfo {
        uint32_t id;
        MessageHandler handler;
    };

    struct RawHandlerInfo {
        uint32_t id;
        RawFrameHandler handler;
    };

    std::unique_ptr<SocketCAN> socket_;
    std::unique_ptr<EpollEventLoop> event_loop_;
    
    // Protocol management
    std::unordered_map<std::string, std::unique_ptr<ICProtocol>> protocols_;
    std::unordered_map<uint32_t, ICProtocol*> id_to_protocol_;
    mutable std::mutex protocols_mutex_;

    // Handler management
    std::vector<HandlerInfo> message_handlers_;
    std::vector<RawHandlerInfo> raw_frame_handlers_;
    mutable std::mutex handlers_mutex_;
    std::atomic<uint32_t> next_handler_id_{1};

    // State management
    std::atomic<bool> running_{false};
    mutable std::mutex statistics_mutex_;
    Statistics statistics_;

    // Event handling
    void handle_socket_event(int fd, uint32_t events);
    void process_received_frame(const CANFrame& frame);
    void dispatch_decoded_message(const DecodedMessage& message, const std::string& protocol_name);
    void dispatch_raw_frame(const CANFrame& frame);
    
    // Protocol management helpers
    void rebuild_id_mapping();
    ICProtocol* find_protocol_for_id(uint32_t can_id) const;
};

} // namespace can_core