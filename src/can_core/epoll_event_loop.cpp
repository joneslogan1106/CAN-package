#include "can_core/epoll_event_loop.hpp"
#include <sys/epoll.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <algorithm>

namespace can_core {

EpollEventLoop::EpollEventLoop() = default;

EpollEventLoop::~EpollEventLoop() {
    stop();
    if (event_thread_ && event_thread_->joinable()) {
        event_thread_->join();
    }
    
    if (epoll_fd_ >= 0) {
        ::close(epoll_fd_);
    }
}

bool EpollEventLoop::initialize() {
    epoll_fd_ = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd_ < 0) {
        std::cerr << "Error creating epoll instance: " << strerror(errno) << std::endl;
        return false;
    }
    
    return true;
}

bool EpollEventLoop::add_fd(int fd, uint32_t events, EventHandler handler) {
    if (epoll_fd_ < 0) {
        std::cerr << "Epoll not initialized" << std::endl;
        return false;
    }

    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;

    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) < 0) {
        std::cerr << "Error adding fd to epoll: " << strerror(errno) << std::endl;
        return false;
    }

    // Store handler
    fd_handlers_.push_back({fd, std::move(handler)});
    
    return true;
}

bool EpollEventLoop::remove_fd(int fd) {
    if (epoll_fd_ < 0) {
        std::cerr << "Epoll not initialized" << std::endl;
        return false;
    }

    if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        std::cerr << "Error removing fd from epoll: " << strerror(errno) << std::endl;
        return false;
    }

    // Remove handler
    fd_handlers_.erase(
        std::remove_if(fd_handlers_.begin(), fd_handlers_.end(),
                      [fd](const FdInfo& info) { return info.fd == fd; }),
        fd_handlers_.end());
    
    return true;
}

bool EpollEventLoop::modify_fd(int fd, uint32_t events) {
    if (epoll_fd_ < 0) {
        std::cerr << "Epoll not initialized" << std::endl;
        return false;
    }

    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;

    if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) < 0) {
        std::cerr << "Error modifying fd in epoll: " << strerror(errno) << std::endl;
        return false;
    }
    
    return true;
}

void EpollEventLoop::run() {
    if (epoll_fd_ < 0) {
        std::cerr << "Epoll not initialized" << std::endl;
        return;
    }

    running_.store(true);
    should_stop_.store(false);
    
    event_loop();
    
    running_.store(false);
}

bool EpollEventLoop::start_async() {
    if (running_.load()) {
        std::cerr << "Event loop already running" << std::endl;
        return false;
    }

    try {
        event_thread_ = std::make_unique<std::thread>(&EpollEventLoop::run, this);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error starting event thread: " << e.what() << std::endl;
        return false;
    }
}

void EpollEventLoop::stop() {
    should_stop_.store(true);
}

void EpollEventLoop::join() {
    if (event_thread_ && event_thread_->joinable()) {
        event_thread_->join();
    }
}

void EpollEventLoop::event_loop() {
    struct epoll_event events[MAX_EVENTS];
    
    while (!should_stop_.load()) {
        int nfds = epoll_wait(epoll_fd_, events, MAX_EVENTS, TIMEOUT_MS);
        
        if (nfds < 0) {
            if (errno == EINTR) {
                continue; // Interrupted by signal, continue
            }
            std::cerr << "Epoll wait error: " << strerror(errno) << std::endl;
            break;
        }
        
        // Process events
        for (int i = 0; i < nfds; ++i) {
            int fd = events[i].data.fd;
            uint32_t event_flags = events[i].events;
            
            FdInfo* info = find_fd_info(fd);
            if (info && info->handler) {
                try {
                    info->handler(fd, event_flags);
                } catch (const std::exception& e) {
                    std::cerr << "Exception in event handler for fd " << fd 
                              << ": " << e.what() << std::endl;
                }
            }
        }
    }
}

EpollEventLoop::FdInfo* EpollEventLoop::find_fd_info(int fd) {
    auto it = std::find_if(fd_handlers_.begin(), fd_handlers_.end(),
                          [fd](const FdInfo& info) { return info.fd == fd; });
    return (it != fd_handlers_.end()) ? &(*it) : nullptr;
}

} // namespace can_core