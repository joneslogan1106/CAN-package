#include "can_core/socket_can.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <fcntl.h>
#include <errno.h>

namespace can_core {

SocketCAN::SocketCAN(const SocketConfig& config) : config_(config) {}

SocketCAN::~SocketCAN() {
    close();
}

SocketCAN::SocketCAN(SocketCAN&& other) noexcept 
    : config_(std::move(other.config_)), socket_fd_(other.socket_fd_) {
    other.socket_fd_ = -1;
}

SocketCAN& SocketCAN::operator=(SocketCAN&& other) noexcept {
    if (this != &other) {
        close();
        config_ = std::move(other.config_);
        socket_fd_ = other.socket_fd_;
        other.socket_fd_ = -1;
    }
    return *this;
}

bool SocketCAN::initialize() {
    // Create CAN socket
    socket_fd_ = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (socket_fd_ < 0) {
        std::cerr << "Error creating CAN socket: " << strerror(errno) << std::endl;
        return false;
    }

    // Setup socket options
    if (!setup_socket_options()) {
        close();
        return false;
    }

    // Bind to interface
    if (!bind_to_interface()) {
        close();
        return false;
    }

    return true;
}

bool SocketCAN::setup_socket_options() {
    // Set loopback option
    int loopback = config_.loopback ? 1 : 0;
    if (setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_LOOPBACK, 
                   &loopback, sizeof(loopback)) < 0) {
        std::cerr << "Error setting loopback option: " << strerror(errno) << std::endl;
        return false;
    }

    // Set receive own messages option
    int recv_own = config_.recv_own_msgs ? 1 : 0;
    if (setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_RECV_OWN_MSGS, 
                   &recv_own, sizeof(recv_own)) < 0) {
        std::cerr << "Error setting recv own msgs option: " << strerror(errno) << std::endl;
        return false;
    }

    // Set socket buffer size
    int buffer_size = static_cast<int>(config_.socket_buffer_size);
    if (setsockopt(socket_fd_, SOL_SOCKET, SO_RCVBUF, 
                   &buffer_size, sizeof(buffer_size)) < 0) {
        std::cerr << "Error setting receive buffer size: " << strerror(errno) << std::endl;
        return false;
    }

    if (setsockopt(socket_fd_, SOL_SOCKET, SO_SNDBUF, 
                   &buffer_size, sizeof(buffer_size)) < 0) {
        std::cerr << "Error setting send buffer size: " << strerror(errno) << std::endl;
        return false;
    }

    // Enable timestamps if requested
    if (config_.enable_timestamps) {
        int timestamp = 1;
        if (setsockopt(socket_fd_, SOL_SOCKET, SO_TIMESTAMP, 
                       &timestamp, sizeof(timestamp)) < 0) {
            std::cerr << "Warning: Could not enable timestamps: " << strerror(errno) << std::endl;
            // Not a fatal error
        }
    }

    return true;
}

bool SocketCAN::bind_to_interface() {
    struct ifreq ifr;
    struct sockaddr_can addr;

    // Get interface index
    std::strncpy(ifr.ifr_name, config_.interface_name.c_str(), IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';
    
    if (ioctl(socket_fd_, SIOCGIFINDEX, &ifr) < 0) {
        std::cerr << "Error getting interface index for " << config_.interface_name 
                  << ": " << strerror(errno) << std::endl;
        return false;
    }

    // Bind socket to interface
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(socket_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Error binding socket to interface " << config_.interface_name 
                  << ": " << strerror(errno) << std::endl;
        return false;
    }

    return true;
}

bool SocketCAN::send_frame(const struct can_frame& frame) {
    if (socket_fd_ < 0) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    ssize_t bytes_sent = write(socket_fd_, &frame, sizeof(struct can_frame));
    if (bytes_sent < 0) {
        std::cerr << "Error sending CAN frame: " << strerror(errno) << std::endl;
        return false;
    }

    if (bytes_sent != sizeof(struct can_frame)) {
        std::cerr << "Incomplete CAN frame sent: " << bytes_sent << " bytes" << std::endl;
        return false;
    }

    return true;
}

bool SocketCAN::receive_frame(CANFrame& frame) {
    if (socket_fd_ < 0) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    // Set up timeout
    fd_set readSet;
    struct timeval timeout;
    
    FD_ZERO(&readSet);
    FD_SET(socket_fd_, &readSet);
    
    timeout.tv_sec = config_.receive_timeout.count() / 1000;
    timeout.tv_usec = (config_.receive_timeout.count() % 1000) * 1000;

    // Wait for data with timeout
    int ret = select(socket_fd_ + 1, &readSet, nullptr, nullptr, &timeout);
    if (ret < 0) {
        std::cerr << "Select error: " << strerror(errno) << std::endl;
        return false;
    } else if (ret == 0) {
        // Timeout
        return false;
    }

    // Read the frame
    ssize_t bytes_read = read(socket_fd_, &frame.frame, sizeof(struct can_frame));
    if (bytes_read < 0) {
        std::cerr << "Error reading CAN frame: " << strerror(errno) << std::endl;
        return false;
    }

    if (bytes_read != sizeof(struct can_frame)) {
        std::cerr << "Incomplete CAN frame received: " << bytes_read << " bytes" << std::endl;
        return false;
    }

    // Set metadata
    frame.timestamp = std::chrono::steady_clock::now();
    frame.interface_name = config_.interface_name;

    return true;
}

void SocketCAN::close() {
    if (socket_fd_ >= 0) {
        ::close(socket_fd_);
        socket_fd_ = -1;
    }
}

} // namespace can_core