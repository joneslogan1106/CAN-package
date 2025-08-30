#include "can_core/can_mirror.hpp"

namespace can_core {

void CANMirror::update_message(const DecodedMessage& message, const std::string& protocol_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Get type hash for the message
    size_t type_hash = std::visit([](const auto& msg) -> size_t {
        return typeid(decltype(msg)).hash_code();
    }, message);
    
    // Store or update the message
    message_store_.insert_or_assign(type_hash, MessageEntry(message, protocol_name));
    
    // Update statistics
    statistics_.total_updates++;
    statistics_.unique_message_types = message_store_.size();
    statistics_.last_update_time = std::chrono::steady_clock::now();
}

void CANMirror::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    message_store_.clear();
    statistics_.unique_message_types = 0;
}

size_t CANMirror::get_message_type_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return message_store_.size();
}

CANMirror::Statistics CANMirror::get_statistics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return statistics_;
}

} // namespace can_core