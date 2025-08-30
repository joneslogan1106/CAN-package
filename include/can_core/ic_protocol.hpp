#pragma once

#include "decoded_message.hpp"
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <optional>

namespace can_core {

/**
 * Abstract base class for CAN protocol implementations
 * Defines the interface for message encoding/decoding and frame handling
 */
class ICProtocol {
public:
    virtual ~ICProtocol() = default;

    /**
     * Get the protocol name/identifier
     * @return Protocol name string
     */
    virtual std::string get_protocol_name() const = 0;

    /**
     * Get the list of CAN IDs this protocol handles
     * @return Vector of CAN IDs (11-bit or 29-bit)
     */
    virtual std::vector<uint32_t> get_handled_ids() const = 0;

    /**
     * Check if this protocol can handle a specific CAN ID
     * @param can_id CAN identifier to check
     * @return true if this protocol handles the ID
     */
    virtual bool handles_id(uint32_t can_id) const = 0;

    /**
     * Decode a CAN frame into a structured message
     * @param frame Raw CAN frame to decode
     * @param result Output parameter for decode result status
     * @return Decoded message variant, or empty if decode failed
     */
    virtual std::optional<DecodedMessage> decode_frame(
        const CANFrame& frame, 
        DecodeResult& result) const = 0;

    /**
     * Encode a structured message into a CAN frame
     * @param message Structured message to encode
     * @param frame Output parameter for encoded CAN frame
     * @return DecodeResult::SUCCESS on success, error code otherwise
     */
    virtual DecodeResult encode_message(
        const DecodedMessage& message, 
        struct can_frame& frame) const = 0;

    /**
     * Validate message data before encoding
     * @param message Message to validate
     * @return true if message is valid for this protocol
     */
    virtual bool validate_message(const DecodedMessage& message) const = 0;

    /**
     * Get protocol-specific configuration or metadata
     * @return Protocol configuration as key-value pairs
     */
    virtual std::map<std::string, std::string> get_protocol_info() const = 0;

    /**
     * Initialize protocol-specific resources
     * Called once during system startup
     * @return true on successful initialization
     */
    virtual bool initialize() { return true; }

    /**
     * Cleanup protocol-specific resources
     * Called during system shutdown
     */
    virtual void shutdown() {}

protected:
    ICProtocol() = default;
};

/**
 * Protocol factory interface for dynamic protocol loading
 */
class IProtocolFactory {
public:
    virtual ~IProtocolFactory() = default;
    
    /**
     * Create a new instance of the protocol
     * @return Unique pointer to protocol instance
     */
    virtual std::unique_ptr<ICProtocol> create_protocol() const = 0;
    
    /**
     * Get the protocol type name
     * @return Protocol type identifier
     */
    virtual std::string get_protocol_type() const = 0;
};

} // namespace can_core