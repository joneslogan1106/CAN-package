#pragma once

#include "can_core/ic_protocol.hpp"

namespace can_protocols {

/**
 * Internal/Custom protocol implementation
 * Handles application-specific CAN messages and custom protocols
 */
class InternalProtocol : public can_core::ICProtocol {
public:
    InternalProtocol();
    ~InternalProtocol() override = default;

    // ICProtocol interface
    std::string get_protocol_name() const override;
    std::vector<uint32_t> get_handled_ids() const override;
    bool handles_id(uint32_t can_id) const override;
    
    std::optional<can_core::DecodedMessage> decode_frame(
        const can_core::CANFrame& frame, 
        can_core::DecodeResult& result) const override;
    
    can_core::DecodeResult encode_message(
        const can_core::DecodedMessage& message, 
        struct can_frame& frame) const override;
    
    bool validate_message(const can_core::DecodedMessage& message) const override;
    std::map<std::string, std::string> get_protocol_info() const override;
    
    bool initialize() override;
    void shutdown() override;

    /**
     * Internal protocol configuration
     */
    struct Config {
        std::vector<uint32_t> handled_ids;
        bool use_extended_ids = false;
        uint32_t base_id = 0x100;
        uint8_t node_id = 0;
    };

    void set_config(const Config& config) { config_ = config; }
    const Config& get_config() const { return config_; }

    /**
     * Add a custom CAN ID to handle
     * @param can_id CAN identifier to add
     */
    void add_handled_id(uint32_t can_id);

    /**
     * Remove a CAN ID from handling
     * @param can_id CAN identifier to remove
     */
    void remove_handled_id(uint32_t can_id);

private:
    Config config_;

    // Internal message type definitions
    static constexpr uint32_t SYSTEM_STATUS_ID = 0x100;
    static constexpr uint32_t MOTOR_COMMAND_ID = 0x101;
    static constexpr uint32_t SENSOR_DATA_ID = 0x102;
    static constexpr uint32_t ERROR_REPORT_ID = 0x103;
    static constexpr uint32_t HEARTBEAT_ID = 0x104;

    // Helper methods
    bool is_internal_id(uint32_t can_id) const;
    
    // Message type decoders
    std::optional<can_core::DecodedMessage> decode_system_status(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_motor_command(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_sensor_data(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_error_report(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_heartbeat(const can_core::CANFrame& frame) const;
};

/**
 * Factory for creating Internal protocol instances
 */
class InternalProtocolFactory : public can_core::IProtocolFactory {
public:
    std::unique_ptr<can_core::ICProtocol> create_protocol() const override;
    std::string get_protocol_type() const override;
};

} // namespace can_protocols