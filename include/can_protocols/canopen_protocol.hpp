#pragma once

#include "can_core/ic_protocol.hpp"

namespace can_protocols {

/**
 * CANopen protocol implementation
 * Handles standard CANopen communication objects and services
 */
class CANopenProtocol : public can_core::ICProtocol {
public:
    CANopenProtocol();
    ~CANopenProtocol() override = default;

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
     * CANopen-specific configuration
     */
    struct Config {
        uint8_t node_id = 1;
        bool enable_pdo = true;
        bool enable_sdo = true;
        bool enable_nmt = true;
        bool enable_heartbeat = true;
    };

    void set_config(const Config& config) { config_ = config; }
    const Config& get_config() const { return config_; }

private:
    Config config_;

    // CANopen function code definitions
    static constexpr uint32_t NMT_FUNCTION_CODE = 0x000;
    static constexpr uint32_t SYNC_FUNCTION_CODE = 0x080;
    static constexpr uint32_t EMCY_FUNCTION_CODE = 0x080;  // Same as SYNC, handled together
    static constexpr uint32_t PDO1_TX_FUNCTION_CODE = 0x180;
    static constexpr uint32_t PDO1_RX_FUNCTION_CODE = 0x200;
    static constexpr uint32_t PDO2_TX_FUNCTION_CODE = 0x280;
    static constexpr uint32_t PDO2_RX_FUNCTION_CODE = 0x300;
    static constexpr uint32_t PDO3_TX_FUNCTION_CODE = 0x380;
    static constexpr uint32_t PDO3_RX_FUNCTION_CODE = 0x400;
    static constexpr uint32_t PDO4_TX_FUNCTION_CODE = 0x480;
    static constexpr uint32_t PDO4_RX_FUNCTION_CODE = 0x500;
    static constexpr uint32_t SDO_TX_FUNCTION_CODE = 0x580;
    static constexpr uint32_t SDO_RX_FUNCTION_CODE = 0x600;
    static constexpr uint32_t HEARTBEAT_FUNCTION_CODE = 0x700;

    // Helper methods
    bool is_canopen_id(uint32_t can_id) const;
    uint8_t extract_node_id(uint32_t can_id) const;
    uint32_t get_function_code(uint32_t can_id) const;
    
    // Message type decoders
    std::optional<can_core::DecodedMessage> decode_pdo(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_sdo(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_nmt(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_heartbeat(const can_core::CANFrame& frame) const;
};

/**
 * Factory for creating CANopen protocol instances
 */
class CANopenProtocolFactory : public can_core::IProtocolFactory {
public:
    std::unique_ptr<can_core::ICProtocol> create_protocol() const override;
    std::string get_protocol_type() const override;
};

} // namespace can_protocols