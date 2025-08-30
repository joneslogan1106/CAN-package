#!/bin/bash

# Virtual CAN Setup Script
# Creates and configures virtual CAN interfaces for testing

set -e

INTERFACE_NAME="vcan0"
BITRATE="500000"

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -i|--interface)
            INTERFACE_NAME="$2"
            shift 2
            ;;
        -b|--bitrate)
            BITRATE="$2"
            shift 2
            ;;
        -h|--help)
            echo "Usage: $0 [options]"
            echo "Options:"
            echo "  -i, --interface <name>  Virtual CAN interface name (default: vcan0)"
            echo "  -b, --bitrate <rate>    CAN bitrate (default: 500000)"
            echo "  -h, --help              Show this help"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

echo "Setting up virtual CAN interface: $INTERFACE_NAME"

# Check if interface already exists
if ip link show "$INTERFACE_NAME" &> /dev/null; then
    echo "Interface $INTERFACE_NAME already exists, bringing it down first..."
    sudo ip link set down "$INTERFACE_NAME"
    sudo ip link delete "$INTERFACE_NAME"
fi

# Create virtual CAN interface
echo "Creating virtual CAN interface..."
sudo modprobe vcan
sudo ip link add dev "$INTERFACE_NAME" type vcan

# Bring interface up
echo "Bringing interface up..."
sudo ip link set up "$INTERFACE_NAME"

# Verify interface is up
if ip link show "$INTERFACE_NAME" | grep -q "UP"; then
    echo "✓ Virtual CAN interface $INTERFACE_NAME is ready!"
    echo ""
    echo "Test commands:"
    echo "  Send test frame:    cansend $INTERFACE_NAME 123#DEADBEEF"
    echo "  Monitor traffic:    candump $INTERFACE_NAME"
    echo "  Use with logger:    can_logger -i $INTERFACE_NAME"
else
    echo "✗ Failed to bring up interface $INTERFACE_NAME"
    exit 1
fi

echo ""
echo "To remove the interface later, run:"
echo "  sudo ip link set down $INTERFACE_NAME"
echo "  sudo ip link delete $INTERFACE_NAME"