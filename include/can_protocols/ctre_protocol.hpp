#pragma once

#include "can_core/ic_protocol.hpp"

namespace can_protocols {

/**
 * CTRE (Cross The Road Electronics) protocol implementation
 * Handles Talon SRX, Victor SPX, and other CTRE motor controller messages
 */
class CTREProtocol : public can_core::ICProtocol {
public:
    CTREProtocol();
    ~CTREProtocol() override = default;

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
     * CTRE device types
     */
    enum class DeviceType : uint8_t {
        TALON_SRX = 0x02,
        VICTOR_SPX = 0x01,
        TALON_FX = 0x21,
        CANCODER = 0x15,
        PIGEON_IMU = 0x60
    };

    /**
     * CTRE-specific configuration
     */
    struct Config {
        std::vector<uint8_t> device_ids;
        bool enable_status_frames = true;
        bool enable_control_frames = true;
        uint16_t status_frame_period_ms = 20;
    };

    void set_config(const Config& config) { config_ = config; }
    const Config& get_config() const { return config_; }

private:
    Config config_;

    // CTRE API IDs (based on CTRE Phoenix documentation)
    static constexpr uint32_t STATUS_1_GENERAL = 0x02041400;
    static constexpr uint32_t STATUS_2_FEEDBACK = 0x02041440;
    static constexpr uint32_t STATUS_3_QUADRATURE = 0x02041480;
    static constexpr uint32_t STATUS_4_AINTEMPVBAT = 0x020414C0;
    static constexpr uint32_t STATUS_6_MISC = 0x02041540;
    static constexpr uint32_t STATUS_7_COMMSTATUS = 0x02041580;
    static constexpr uint32_t STATUS_8_PULSEWIDTH = 0x020415C0;
    static constexpr uint32_t STATUS_9_MOTPROFBUFFER = 0x02041600;
    static constexpr uint32_t STATUS_10_MOTIONMAGIC = 0x02041640;
    static constexpr uint32_t STATUS_11_UARTGADGETEER = 0x02041680;
    static constexpr uint32_t STATUS_12_FEEDBACK1 = 0x020416C0;
    static constexpr uint32_t STATUS_13_PID1 = 0x02041700;
    static constexpr uint32_t STATUS_14_TURN_PIDFDF1 = 0x02041740;
    static constexpr uint32_t STATUS_15_FIRMWAREAPISTATUS = 0x02041780;

    static constexpr uint32_t CONTROL_1_GENERAL = 0x02040000;
    static constexpr uint32_t CONTROL_3_GENERAL = 0x02040080;
    static constexpr uint32_t CONTROL_5_GENERAL = 0x02040100;
    static constexpr uint32_t CONTROL_6_GENERAL = 0x02040140;

    // Helper methods
    bool is_ctre_id(uint32_t can_id) const;
    uint8_t extract_device_id(uint32_t can_id) const;
    DeviceType get_device_type(uint32_t can_id) const;
    uint32_t get_api_id(uint32_t can_id) const;
    
    // Message type decoders
    std::optional<can_core::DecodedMessage> decode_status_frame(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_control_frame(const can_core::CANFrame& frame) const;
    
    // Specific status frame decoders
    std::optional<can_core::DecodedMessage> decode_status_1(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_status_2(const can_core::CANFrame& frame) const;
    std::optional<can_core::DecodedMessage> decode_status_3(const can_core::CANFrame& frame) const;
};

/**
 * Factory for creating CTRE protocol instances
 */
class CTREProtocolFactory : public can_core::IProtocolFactory {
public:
    std::unique_ptr<can_core::ICProtocol> create_protocol() const override;
    std::string get_protocol_type() const override;
};

} // namespace can_protocols