# CAN Processing Library

A comprehensive C++ library for Controller Area Network (CAN) communication using SocketCAN on Linux systems.

## Overview

This library provides a robust framework for CAN bus communication with support for multiple protocols, real-time processing, and extensible message handling.

**Core Features:**
- SocketCAN integration for Linux systems
- Multi-protocol support (CANopen, CTRE, custom protocols)
- Real-time frame processing with epoll-based event loops
- Automatic message decoding/encoding from DBC files
- Thread-safe operations
- ROS2 integration support

**Success Criteria:**
- ✅ CAN frames can be received and sent
- ✅ Implementation of SocketCAN using C++
- ✅ Simulation support with virtual CAN (vcan)

## Quick Start

### Prerequisites
- Linux system with SocketCAN support
- C++17 or later
- CMake 3.16+
- Optional: ROS2 (for ROS2 integration)

### Building

```bash
# Clone and build
git clone <repository-url>
cd can_processing_library

# Use the build script (recommended)
./build.sh

# Or build manually
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Set Up Virtual CAN for Testing

```bash
# Use the setup script
./tools/setup_vcan.sh

# Or manually
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

### Run Examples

```bash
# From build directory
./examples/basic_can_example

# Monitor CAN traffic
./tools/can_logger -i vcan0

# Send test messages
cansend vcan0 123#DEADBEEF
```

## Basic Usage

### Simple CAN Client
```cpp
#include "can_core/can_client.hpp"

int main() {
    // Configure client
    can_core::CANClient::Config config;
    config.socket_config.interface_name = "can0";
    config.enable_mirror = true;
    
    can_core::CANClient client(config);
    
    // Initialize and start
    if (!client.initialize() || !client.start()) {
        return 1;
    }
    
    // Register message handler
    auto handler = [](const can_core::message_types::MotorStatus& msg) {
        std::cout << "Motor " << (int)msg.motor_id 
                  << ": " << msg.velocity_rpm << " RPM" << std::endl;
    };
    
    client.register_handler<can_core::message_types::MotorStatus>(handler);
    
    // Send a message
    can_core::message_types::MotorStatus motor_msg;
    motor_msg.motor_id = 1;
    motor_msg.velocity_rpm = 1500.0f;
    client.send_message(motor_msg);
    
    return 0;
}
```

### Configuration File
```yaml
socket:
  interface_name: "can0"
  receive_timeout_ms: 1000

protocols:
  - name: "internal"
    type: "Internal"
    enabled: true
    config:
      handled_ids: [0x100, 0x101, 0x102]

mirror:
  enabled: true
```

## Architecture

The library follows a modular design with clear separation between core functionality and protocol-specific implementations:

```
can_processing_library/
├── include/can_core/          # Core CAN infrastructure
├── include/can_protocols/     # Protocol implementations
├── src/                       # Source implementations
├── generated/                 # Auto-generated message types
├── config/                    # Configuration files
├── tools/                     # Development utilities
├── examples/                  # Usage examples
└── test/                      # Unit tests
```

### Key Components

- **CANClient**: High-level interface for CAN communication
- **CANRouter**: Message routing and protocol dispatch
- **SocketCAN**: Low-level SocketCAN wrapper
- **EpollEventLoop**: High-performance event processing
- **ICProtocol**: Abstract protocol interface
- **CANMirror**: Message state tracking for polling

## Supported Protocols

- **Internal Protocol**: Custom application messages
- **CANopen**: Industrial automation standard
- **CTRE Protocol**: Motor controller messages
- **Extensible**: Easy to add new protocols

## Development Tools

### Code Generation
```bash
# Generate C++ code from DBC files
./tools/dbc_codegen.py messages.dbc -o generated/

# Validate YAML configuration
./tools/validate_yaml.py config/can_socket.yaml
```

### Monitoring and Debugging
```bash
# Log all CAN traffic
./tools/can_logger -i can0

# Log only decoded messages
./tools/can_logger -i can0 --no-raw
```

## Testing

```bash
# Build with tests
./build.sh -r

# Run tests manually
cd build && ctest --output-on-failure
```

## ROS2 Integration

```bash
# Build with ROS2 support
./build.sh --ros2

# Use in ROS2 packages
find_package(can_processing_library REQUIRED)
target_link_libraries(your_node can_processing_library)
```

## Performance Features

- **Zero-copy message processing** where possible
- **Epoll-based event loops** for minimal latency
- **Lock-free statistics** counters
- **Configurable buffer sizes** and timeouts
- **Real-time capable** design

## Documentation

- [Getting Started Guide](docs/GETTING_STARTED.md)
- [API Documentation](docs/API.md)
- [Protocol Implementation](docs/PROTOCOLS.md)
- [Examples](examples/)

## Contributing

1. Fork the repository
2. Create a feature branch
3. Add tests for new functionality
4. Ensure all tests pass
5. Submit a pull request

## License

This project is licensed under the Apache License 2.0 - see the LICENSE file for details.

## Acknowledgments

- Built on Linux SocketCAN framework
- Inspired by automotive and industrial CAN protocols
- Designed for real-time robotics applications