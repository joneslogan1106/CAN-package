#pragma once

#include "decoded_message.hpp"
#include <unordered_map>
#include <mutex>
#include <chrono>
#include <optional>

namespace can_core {

/**
 * Message state tracker for polling-based consumers
 * Maintains the latest received value for each message type
 * Thread-safe for concurrent read/write access
 */
class CANMirror {
public:
    CANMirror() = default;
    ~CANMirror() = default;

    // Non-copyable, non-movable (contains mutex)
    CANMirror(const CANMirror&) = delete;
    CANMirror& operator=(const CANMirror&) = delete;
    CANMirror(CANMirror&&) = delete;
    CANMirror& operator=(CANMirror&&) = delete;

    /**
     * Update the mirror with a new message
     * Called by the router when messages are decoded
     * @param message Decoded message to store
     * @param protocol_name Name of protocol that decoded the message
     */
    void update_message(const DecodedMessage& message, const std::string& protocol_name);

    /**
     * Get the latest message of a specific type
     * @return Optional containing the latest message, or nullopt if not available
     */
    template<typename MessageType>
    std::optional<MessageType> get_latest_message() const;

    /**
     * Check if a message of the specified type has been received
     * @return true if message type has been seen
     */
    template<typename MessageType>
    bool has_message() const;

    /**
     * Get the timestamp of the last update for a message type
     * @return Optional containing timestamp, or nullopt if type not seen
     */
    template<typename MessageType>
    std::optional<std::chrono::steady_clock::time_point> get_last_update_time() const;

    /**
     * Check if a message type is stale (older than specified duration)
     * @param max_age Maximum age before considering message stale
     * @return true if message exists but is older than max_age
     */
    template<typename MessageType>
    bool is_message_stale(std::chrono::milliseconds max_age) const;

    /**
     * Clear all stored messages
     */
    void clear();

    /**
     * Get the number of different message types currently stored
     * @return Count of unique message types
     */
    size_t get_message_type_count() const;

    /**
     * Get statistics about mirror usage
     */
    struct Statistics {
        size_t total_updates = 0;
        size_t unique_message_types = 0;
        std::chrono::steady_clock::time_point last_update_time;
    };

    Statistics get_statistics() const;

private:
    struct MessageEntry {
        DecodedMessage message;
        std::string protocol_name;
        std::chrono::steady_clock::time_point timestamp;
        
        MessageEntry(const DecodedMessage& msg, const std::string& proto)
            : message(msg), protocol_name(proto), timestamp(std::chrono::steady_clock::now()) {}
    };

    mutable std::mutex mutex_;
    std::unordered_map<size_t, MessageEntry> message_store_;
    Statistics statistics_;

    // Helper to get type hash for variant types
    template<typename MessageType>
    size_t get_type_hash() const {
        return typeid(MessageType).hash_code();
    }
};

// Template implementations
template<typename MessageType>
std::optional<MessageType> CANMirror::get_latest_message() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t type_hash = get_type_hash<MessageType>();
    auto it = message_store_.find(type_hash);
    
    if (it != message_store_.end()) {
        if (std::holds_alternative<MessageType>(it->second.message)) {
            return std::get<MessageType>(it->second.message);
        }
    }
    
    return std::nullopt;
}

template<typename MessageType>
bool CANMirror::has_message() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t type_hash = get_type_hash<MessageType>();
    auto it = message_store_.find(type_hash);
    
    return (it != message_store_.end() && 
            std::holds_alternative<MessageType>(it->second.message));
}

template<typename MessageType>
std::optional<std::chrono::steady_clock::time_point> CANMirror::get_last_update_time() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t type_hash = get_type_hash<MessageType>();
    auto it = message_store_.find(type_hash);
    
    if (it != message_store_.end()) {
        return it->second.timestamp;
    }
    
    return std::nullopt;
}

template<typename MessageType>
bool CANMirror::is_message_stale(std::chrono::milliseconds max_age) const {
    auto last_update = get_last_update_time<MessageType>();
    if (!last_update) {
        return false; // No message received yet
    }
    
    auto now = std::chrono::steady_clock::now();
    auto age = std::chrono::duration_cast<std::chrono::milliseconds>(now - *last_update);
    
    return age > max_age;
}

} // namespace can_core