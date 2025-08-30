#include "can_core/can_router.hpp"
#include <sys/epoll.h>
#include <iostream>
#include <algorithm>

namespace can_core {

CANRouter::CANRouter() = default;

CANRouter::~CANRouter() {
    stop();
}

bool CANRouter::initialize(const SocketConfig& config) {
    // Create socket
    socket_ = std::make_unique<SocketCAN>(config);
    if (!socket_->initialize()) {
        std::cerr << "Failed to initialize CAN socket" << std::endl;
        return false;
    }

    // Create event loop
    event_loop_ = std::make_unique<EpollEventLoop>();
    if (!event_loop_->initialize()) {
        std::cerr << "Failed to initialize event loop" << std::endl;
        return false;
    }

    return true;
}

bool CANRouter::register_protocol(std::unique_ptr<ICProtocol> protocol) {
    if (!protocol) {
        std::cerr << "Cannot register null protocol" << std::endl;
        return false;
    }

    std::lock_guard<std::mutex> lock(protocols_mutex_);
    
    std::string name = protocol->get_protocol_name();
    if (protocols_.find(name) != protocols_.end()) {
        std::cerr << "Protocol " << name << " already registered" << std::endl;
        return false;
    }

    if (!protocol->initialize()) {
        std::cerr << "Failed to initialize protocol " << name << std::endl;
        return false;
    }

    protocols_[name] = std::move(protocol);
    rebuild_id_mapping();
    
    return true;
}

bool CANRouter::unregister_protocol(const std::string& protocol_name) {
    std::lock_guard<std::mutex> lock(protocols_mutex_);
    
    auto it = protocols_.find(protocol_name);
    if (it == protocols_.end()) {
        return false;
    }

    it->second->shutdown();
    protocols_.erase(it);
    rebuild_id_mapping();
    
    return true;
}

uint32_t CANRouter::register_message_handler(MessageHandler handler) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    uint32_t id = next_handler_id_.fetch_add(1);
    message_handlers_.push_back({id, std::move(handler)});
    
    return id;
}

uint32_t CANRouter::register_raw_frame_handler(RawFrameHandler handler) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    uint32_t id = next_handler_id_.fetch_add(1);
    raw_frame_handlers_.push_back({id, std::move(handler)});
    
    return id;
}

bool CANRouter::remove_message_handler(uint32_t handler_id) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    auto it = std::find_if(message_handlers_.begin(), message_handlers_.end(),
                          [handler_id](const HandlerInfo& info) { 
                              return info.id == handler_id; 
                          });
    
    if (it != message_handlers_.end()) {
        message_handlers_.erase(it);
        return true;
    }
    
    return false;
}

bool CANRouter::remove_raw_frame_handler(uint32_t handler_id) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    auto it = std::find_if(raw_frame_handlers_.begin(), raw_frame_handlers_.end(),
                          [handler_id](const RawHandlerInfo& info) { 
                              return info.id == handler_id; 
                          });
    
    if (it != raw_frame_handlers_.end()) {
        raw_frame_handlers_.erase(it);
        return true;
    }
    
    return false;
}

bool CANRouter::send_message(const DecodedMessage& message) {
    std::lock_guard<std::mutex> lock(protocols_mutex_);
    
    // Find a protocol that can encode this message
    for (const auto& [name, protocol] : protocols_) {
        if (protocol->validate_message(message)) {
            struct can_frame frame;
            DecodeResult result = protocol->encode_message(message, frame);
            
            if (result == DecodeResult::SUCCESS) {
                bool sent = socket_->send_frame(frame);
                if (sent) {
                    std::lock_guard<std::mutex> stats_lock(statistics_mutex_);
                    statistics_.frames_sent++;
                }
                return sent;
            }
        }
    }
    
    std::cerr << "No protocol found to encode message" << std::endl;
    return false;
}

bool CANRouter::send_raw_frame(const struct can_frame& frame) {
    bool sent = socket_->send_frame(frame);
    if (sent) {
        std::lock_guard<std::mutex> lock(statistics_mutex_);
        statistics_.frames_sent++;
    }
    return sent;
}

bool CANRouter::start() {
    if (running_.load()) {
        return true; // Already running is OK
    }

    // Add socket to event loop
    int socket_fd = socket_->get_socket_fd();
    if (socket_fd < 0) {
        std::cerr << "Invalid socket file descriptor" << std::endl;
        return false;
    }

    auto socket_handler = [this](int fd, uint32_t events) {
        this->handle_socket_event(fd, events);
    };

    if (!event_loop_->add_fd(socket_fd, EPOLLIN, socket_handler)) {
        std::cerr << "Failed to add socket to event loop" << std::endl;
        return false;
    }

    // Start event loop
    if (!event_loop_->start_async()) {
        std::cerr << "Failed to start event loop" << std::endl;
        return false;
    }

    running_.store(true);
    return true;
}

void CANRouter::stop() {
    if (!running_.load()) {
        return;
    }

    running_.store(false);
    
    if (event_loop_) {
        event_loop_->stop();
        event_loop_->join();
    }
}

CANRouter::Statistics CANRouter::get_statistics() const {
    std::lock_guard<std::mutex> lock(statistics_mutex_);
    return statistics_;
}

void CANRouter::reset_statistics() {
    std::lock_guard<std::mutex> lock(statistics_mutex_);
    statistics_ = Statistics{};
}

void CANRouter::handle_socket_event([[maybe_unused]] int fd, uint32_t events) {
    if (events & EPOLLIN) {
        CANFrame frame;
        if (socket_->receive_frame(frame)) {
            {
                std::lock_guard<std::mutex> lock(statistics_mutex_);
                statistics_.frames_received++;
            }
            process_received_frame(frame);
        }
    }
    
    if (events & (EPOLLERR | EPOLLHUP)) {
        std::cerr << "Socket error or hangup detected" << std::endl;
        // Handle socket error
    }
}

void CANRouter::process_received_frame(const CANFrame& frame) {
    // Dispatch raw frame to handlers
    dispatch_raw_frame(frame);
    
    // Try to decode with registered protocols
    std::lock_guard<std::mutex> lock(protocols_mutex_);
    
    ICProtocol* protocol = find_protocol_for_id(frame.frame.can_id);
    if (protocol) {
        DecodeResult result;
        auto decoded = protocol->decode_frame(frame, result);
        
        if (result == DecodeResult::SUCCESS && decoded) {
            {
                std::lock_guard<std::mutex> stats_lock(statistics_mutex_);
                statistics_.frames_decoded++;
            }
            dispatch_decoded_message(*decoded, protocol->get_protocol_name());
        } else {
            std::lock_guard<std::mutex> stats_lock(statistics_mutex_);
            if (result == DecodeResult::UNKNOWN_ID) {
                statistics_.unknown_ids++;
            } else {
                statistics_.decode_errors++;
            }
        }
    } else {
        std::lock_guard<std::mutex> stats_lock(statistics_mutex_);
        statistics_.unknown_ids++;
    }
}

void CANRouter::dispatch_decoded_message(const DecodedMessage& message, const std::string& protocol_name) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    for (const auto& handler_info : message_handlers_) {
        try {
            handler_info.handler(message, protocol_name);
        } catch (const std::exception& e) {
            std::cerr << "Exception in message handler: " << e.what() << std::endl;
        }
    }
}

void CANRouter::dispatch_raw_frame(const CANFrame& frame) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    
    for (const auto& handler_info : raw_frame_handlers_) {
        try {
            handler_info.handler(frame);
        } catch (const std::exception& e) {
            std::cerr << "Exception in raw frame handler: " << e.what() << std::endl;
        }
    }
}

void CANRouter::rebuild_id_mapping() {
    id_to_protocol_.clear();
    
    for (const auto& [name, protocol] : protocols_) {
        auto handled_ids = protocol->get_handled_ids();
        for (uint32_t id : handled_ids) {
            id_to_protocol_[id] = protocol.get();
        }
    }
}

ICProtocol* CANRouter::find_protocol_for_id(uint32_t can_id) const {
    auto it = id_to_protocol_.find(can_id);
    if (it != id_to_protocol_.end()) {
        return it->second;
    }
    
    // Fallback: check each protocol's handles_id method
    for (const auto& [name, protocol] : protocols_) {
        if (protocol->handles_id(can_id)) {
            return protocol.get();
        }
    }
    
    return nullptr;
}

} // namespace can_core