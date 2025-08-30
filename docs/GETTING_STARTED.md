# Getting Started with CAN Processing Library

## Prerequisites

### System Requirements
- Linux system with SocketCAN support (kernel 2.6.25+)
- C++17 compatible compiler (GCC 7+, Clang 5+)
- CMake 3.16 or later
- Git

### Optional Dependencies
- ROS2 (for ROS2 integration)
- Python 3.6+ (for development tools)
- can-utils (for testing with real CAN interfaces)

## Installation

### 1. Clone the Repository
```bash
git clone <repository-url>
cd can_processing_library
```

### 2. Build the Library
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 3. Install (Optional)
```bash
sudo make install
```

## Quick Start

### 1. Set Up Virtual CAN Interface
For testing without real CAN hardware:

```bash
# Run the setup script
./tools/setup_vcan.sh

# Or manually:
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

### 2. Run the Basic Example
```bash
# From build directory
./examples/basic_can_example
```

### 3. Monitor CAN Traffic
In another terminal:
```bash
# Using the built-in logger
./tools/can_logger -i vcan0

# Or using candump (if can-utils installed)
candump vcan0
```

### 4. Send Test Messages
```bash
# Send a test CAN frame
cansend vcan0 123#DEADBEEF

# Or use the Python test script
python3 tools/send_test_messages.py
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
    
    // Your application logic here
    
    return 0;
}
```

### Sending Messages
```cpp
// Create a message
can_core::message_types::MotorStatus motor_msg;
motor_msg.motor_id = 1;
motor_msg.velocity_rpm = 1500.0f;
motor_msg.enabled = true;

// Send it
client.send_message(motor_msg);
```

### Polling Interface
```cpp
// Check if message received
if (client.has_message<can_core::message_types::MotorStatus>()) {
    auto latest = client.get_latest_message<can_core::message_types::MotorStatus>();
    if (latest) {
        std::cout << "Latest RPM: " << latest->velocity_rpm << std::endl;
    }
}
```

## Configuration

### YAML Configuration File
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

### Loading Configuration
```cpp
can_core::CANClient::Config config;
config.config_file_path = "config/my_config.yaml";

can_core::CANClient client(config);
```

## Development Tools

### Validate Configuration
```bash
./tools/validate_yaml.py config/can_socket.yaml
```

### Generate Code from DBC
```bash
./tools/dbc_codegen.py my_messages.dbc -o generated/
```

### Monitor and Log
```bash
# Log all traffic
./tools/can_logger -i can0

# Log only decoded messages
./tools/can_logger -i can0 --no-raw
```

## Troubleshooting

### Common Issues

1. **Permission Denied on CAN Interface**
   ```bash
   sudo usermod -a -G dialout $USER
   # Log out and back in
   ```

2. **Interface Not Found**
   ```bash
   # Check available interfaces
   ip link show
   
   # For virtual CAN
   sudo modprobe vcan
   ```

3. **Build Errors**
   ```bash
   # Install dependencies
   sudo apt-get install build-essential cmake
   
   # Clean build
   rm -rf build && mkdir build && cd build
   cmake .. && make
   ```

### Getting Help

- Check the [API Documentation](API.md)
- Review [Examples](../examples/)
- See [Troubleshooting Guide](TROUBLESHOOTING.md)

## Next Steps

- Read the [Architecture Overview](ARCHITECTURE.md)
- Explore [Protocol Implementation](PROTOCOLS.md)
- Learn about [ROS2 Integration](ROS2_INTEGRATION.md)
- Check out [Performance Tuning](PERFORMANCE.md)