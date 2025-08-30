#pragma once

#include <functional>
#include <vector>
#include <memory>
#include <atomic>
#include <thread>

namespace can_core {

/**
 * Event handler callback type
 * @param fd File descriptor that triggered the event
 * @param events Epoll event flags (EPOLLIN, EPOLLOUT, etc.)
 */
using EventHandler = std::function<void(int fd, uint32_t events)>;

/**
 * High-performance epoll-based event loop for CAN socket monitoring
 * Provides real-time capable event processing with minimal latency
 */
class EpollEventLoop {
public:
    EpollEventLoop();
    ~EpollEventLoop();

    // Non-copyable, non-movable (manages system resources)
    EpollEventLoop(const EpollEventLoop&) = delete;
    EpollEventLoop& operator=(const EpollEventLoop&) = delete;
    EpollEventLoop(EpollEventLoop&&) = delete;
    EpollEventLoop& operator=(EpollEventLoop&&) = delete;

    /**
     * Initialize the epoll instance
     * @return true on success, false on failure
     */
    bool initialize();

    /**
     * Add a file descriptor to monitor
     * @param fd File descriptor to monitor
     * @param events Epoll events to monitor (EPOLLIN, EPOLLOUT, etc.)
     * @param handler Callback function for events on this fd
     * @return true on success, false on failure
     */
    bool add_fd(int fd, uint32_t events, EventHandler handler);

    /**
     * Remove a file descriptor from monitoring
     * @param fd File descriptor to remove
     * @return true on success, false on failure
     */
    bool remove_fd(int fd);

    /**
     * Modify events for an existing file descriptor
     * @param fd File descriptor to modify
     * @param events New event mask
     * @return true on success, false on failure
     */
    bool modify_fd(int fd, uint32_t events);

    /**
     * Start the event loop in the current thread (blocking)
     * Call stop() from another thread to terminate
     */
    void run();

    /**
     * Start the event loop in a separate thread (non-blocking)
     * @return true if thread started successfully
     */
    bool start_async();

    /**
     * Stop the event loop
     * Thread-safe, can be called from any thread
     */
    void stop();

    /**
     * Check if the event loop is currently running
     * @return true if running, false otherwise
     */
    bool is_running() const noexcept { return running_.load(); }

    /**
     * Wait for the async thread to complete (if started with start_async)
     */
    void join();

private:
    struct FdInfo {
        int fd;
        EventHandler handler;
    };

    int epoll_fd_ = -1;
    std::atomic<bool> running_{false};
    std::atomic<bool> should_stop_{false};
    std::vector<FdInfo> fd_handlers_;
    std::unique_ptr<std::thread> event_thread_;

    static constexpr int MAX_EVENTS = 64;
    static constexpr int TIMEOUT_MS = 100;

    void event_loop();
    FdInfo* find_fd_info(int fd);
};

} // namespace can_core