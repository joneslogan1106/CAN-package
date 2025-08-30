#!/bin/bash

# Test script to verify the CAN system is working

echo "Testing CAN Processing Library System"
echo "====================================="

# Check if vcan0 exists
if ! ip link show vcan0 &> /dev/null; then
    echo "Setting up virtual CAN interface..."
    ./tools/setup_vcan.sh
fi

echo ""
echo "1. Testing CAN logger (will run for 3 seconds)..."
timeout 3s ./build/tools/can_logger -i vcan0 &
LOGGER_PID=$!

sleep 1

echo ""
echo "2. Sending test CAN frames..."
if command -v cansend &> /dev/null; then
    cansend vcan0 123#DEADBEEF
    cansend vcan0 456#12345678
    cansend vcan0 100#0101F4430000020000  # Motor status message
else
    echo "cansend not available, skipping raw frame test"
fi

sleep 1

echo ""
echo "3. Running basic example (will run for 2 seconds)..."
timeout 2s ./build/examples/basic_can_example

wait $LOGGER_PID 2>/dev/null

echo ""
echo "4. Running unit tests..."
cd build && ctest --output-on-failure

echo ""
echo "✅ CAN Processing Library system test completed!"
echo ""
echo "Available tools:"
echo "  - ./build/examples/basic_can_example"
echo "  - ./build/tools/can_logger -i vcan0"
echo "  - ./tools/validate_yaml.py config/can_socket.yaml"
echo "  - ./tools/dbc_codegen.py --help"