#include "can_core/can_client.hpp"
#include "can_protocols/canopen_protocol.hpp"
#include "can_protocols/ctre_protocol.hpp"
#include "can_protocols/internal_protocol.hpp"
#include <iostream>

namespace can_core {

CANClient::CANClient() {
    router_ = std::make_unique<CANRouter>();
}

CANClient::CANClient(const Config& config) : config_(config) {
    router_ = std::make_unique<CANRouter>();
    
    if (config_.enable_mirror) {
        mirror_ = std::make_unique<CANMirror>();
    }
}

CANClient::~CANClient() {
    stop();
}

CANClient::CANClient(CANClient&& other) noexcept 
    : config_(std::move(other.config_)),
      router_(std::move(other.router_)),
      mirror_(std::move(other.mirror_)),
      initialized_(other.initialized_) {
    other.initialized_ = false;
}

CANClient& CANClient::operator=(CANClient&& other) noexcept {
    if (this != &other) {
        stop();
        config_ = std::move(other.config_);
        router_ = std::move(other.router_);
        mirror_ = std::move(other.mirror_);
        initialized_ = other.initialized_;
        other.initialized_ = false;
    }
    return *this;
}

bool CANClient::initialize() {
    if (initialized_) {
        std::cerr << "Client already initialized" << std::endl;
        return false;
    }

    // Initialize router
    if (!router_->initialize(config_.socket_config)) {
        std::cerr << "Failed to initialize CAN router" << std::endl;
        return false;
    }

    // Load configuration if specified
    if (!config_.config_file_path.empty()) {
        if (!load_config(config_.config_file_path)) {
            std::cerr << "Failed to load configuration from " << config_.config_file_path << std::endl;
            return false;
        }
    } else {
        // Setup default protocols
        setup_default_protocols();
    }

    // Setup mirror if enabled
    if (mirror_) {
        auto mirror_handler = [this](const DecodedMessage& msg, const std::string& protocol) {
            mirror_->update_message(msg, protocol);
        };
        router_->register_message_handler(mirror_handler);
    }

    initialized_ = true;

    // Auto-start if configured
    if (config_.auto_start) {
        return start();
    }

    return true;
}

bool CANClient::start() {
    if (!initialized_) {
        std::cerr << "Client not initialized" << std::endl;
        return false;
    }

    return router_->start();
}

void CANClient::stop() {
    if (router_) {
        router_->stop();
    }
}

bool CANClient::is_running() const {
    return router_ && router_->is_running();
}

uint32_t CANClient::register_message_handler(MessageHandler handler) {
    if (!router_) {
        return 0;
    }
    return router_->register_message_handler(std::move(handler));
}

bool CANClient::remove_handler(uint32_t handler_id) {
    if (!router_) {
        return false;
    }
    return router_->remove_message_handler(handler_id);
}

bool CANClient::send_message(const DecodedMessage& message) {
    if (!router_) {
        return false;
    }
    return router_->send_message(message);
}

bool CANClient::send_frame(const struct can_frame& frame) {
    if (!router_) {
        return false;
    }
    return router_->send_raw_frame(frame);
}

CANRouter::Statistics CANClient::get_statistics() const {
    if (!router_) {
        return {};
    }
    return router_->get_statistics();
}

void CANClient::reset_statistics() {
    if (router_) {
        router_->reset_statistics();
    }
}

bool CANClient::load_config([[maybe_unused]] const std::string& config_path) {
    // TODO: Implement YAML configuration loading
    std::cerr << "Configuration loading not yet implemented" << std::endl;
    return false;
}

void CANClient::setup_default_protocols() {
    // Register default protocols
    
    // CANopen protocol
    auto canopen = std::make_unique<can_protocols::CANopenProtocol>();
    if (!router_->register_protocol(std::move(canopen))) {
        std::cerr << "Failed to register CANopen protocol" << std::endl;
    }

    // CTRE protocol
    auto ctre = std::make_unique<can_protocols::CTREProtocol>();
    if (!router_->register_protocol(std::move(ctre))) {
        std::cerr << "Failed to register CTRE protocol" << std::endl;
    }

    // Internal protocol
    auto internal = std::make_unique<can_protocols::InternalProtocol>();
    if (!router_->register_protocol(std::move(internal))) {
        std::cerr << "Failed to register Internal protocol" << std::endl;
    }
}

} // namespace can_core