#ifndef AION_NET_EPOLL_H
#define AION_NET_EPOLL_H

#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <vector>
#include <functional>
#include <memory>
#include <stdexcept>
#include <iostream>
#include <thread>
#include <atomic>
#include "../../libaion/include/AionVector.h"
#include "../../libaion/include/AionString.h"

namespace aion {
namespace net {

    // FIRST PRINCIPLES:
    // 1. Edge-Triggered (EPOLLET): Only wake up when state changes.
    // 2. Non-Blocking I/O: Mandatory for ET.
    // 3. User Data Pointer: Store the Context* directly in epoll_event.data.ptr.

    using EventCallback = std::function<void(int fd)>;

    struct ConnectionContext {
        int fd;
        // Buffers
        // State (Reading Header, Reading Body, Writing)
        EventCallback on_read;
        EventCallback on_write;
        EventCallback on_close;
    };

    class EpollServer {
    private:
        int epoll_fd_;
        int server_fd_;
        std::atomic<bool> running_;
        int port_;

        static const int MAX_EVENTS = 1024;
        struct epoll_event events_[MAX_EVENTS];

        // Thread Pool for Task Execution (Simplified here)
        // In prod: Work Stealing Queue

    public:
        EpollServer(int port) : port_(port), running_(false) {
            // 1. Create Epoll
            epoll_fd_ = epoll_create1(0);
            if (epoll_fd_ == -1) throw std::runtime_error("Epoll Create Failed");

            // 2. Create Socket
            server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
            if (server_fd_ == -1) throw std::runtime_error("Socket Create Failed");

            set_nonblocking(server_fd_);

            // Reuse Addr
            int opt = 1;
            setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

            // Bind
            struct sockaddr_in addr;
            std::memset(&addr, 0, sizeof(addr));
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = INADDR_ANY;
            addr.sin_port = htons(port_);

            if (bind(server_fd_, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
                throw std::runtime_error("Bind Failed");
            }

            if (listen(server_fd_, SOMAXCONN) == -1) {
                throw std::runtime_error("Listen Failed");
            }

            // 3. Add Server Socket
            struct epoll_event ev;
            ev.events = EPOLLIN | EPOLLET;
            ev.data.fd = server_fd_; // Special case: store FD in data.fd for listener

            if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, server_fd_, &ev) == -1) {
                throw std::runtime_error("Epoll Add Listener Failed");
            }
        }

        ~EpollServer() {
            stop();
            close(server_fd_);
            close(epoll_fd_);
        }

        void run() {
            running_ = true;
            std::cout << "[AION NET] Server listening on port " << port_ << " (Epoll ET)" << std::endl;

            while (running_) {
                int nfds = epoll_wait(epoll_fd_, events_, MAX_EVENTS, -1);

                if (nfds == -1) {
                    if (errno == EINTR) continue;
                    perror("epoll_wait");
                    break;
                }

                for (int i = 0; i < nfds; ++i) {
                    if (events_[i].data.fd == server_fd_) {
                        handle_accept();
                    } else {
                        handle_event(events_[i]);
                    }
                }
            }
        }

        void stop() {
            running_ = false;
        }

        // API for users to register handlers
        // ...

    private:
        void set_nonblocking(int fd) {
            int flags = fcntl(fd, F_GETFL, 0);
            if (flags == -1) throw std::runtime_error("F_GETFL Failed");
            if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) throw std::runtime_error("F_SETFL Failed");
        }

        void handle_accept() {
            struct sockaddr_in client_addr;
            socklen_t len = sizeof(client_addr);

            while (true) {
                int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &len);
                if (client_fd == -1) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break; // No more connections
                    } else {
                        perror("accept");
                        break;
                    }
                }

                set_nonblocking(client_fd);

                // Create Context
                ConnectionContext* ctx = new ConnectionContext();
                ctx->fd = client_fd;
                ctx->on_read = std::bind(&EpollServer::default_read, this, std::placeholders::_1);

                struct epoll_event ev;
                ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP | EPOLLONESHOT;
                // ONESHOT ensures only one thread handles this FD at a time.
                // We must re-arm it later.
                ev.data.ptr = ctx;

                if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
                    perror("epoll_ctl: add client");
                    close(client_fd);
                    delete ctx;
                }
            }
        }

        void handle_event(struct epoll_event& ev) {
            ConnectionContext* ctx = static_cast<ConnectionContext*>(ev.data.ptr);

            if (ev.events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP)) {
                close_connection(ctx);
                return;
            }

            if (ev.events & EPOLLIN) {
                // Dispatch Read
                if (ctx->on_read) ctx->on_read(ctx->fd);

                // Re-arm ONESHOT
                // Note: Only re-arm if connection still open
                // epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, ctx->fd, &ev);
            }

            if (ev.events & EPOLLOUT) {
                if (ctx->on_write) ctx->on_write(ctx->fd);
            }
        }

        void close_connection(ConnectionContext* ctx) {
            epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, ctx->fd, nullptr);
            close(ctx->fd);
            if (ctx->on_close) ctx->on_close(ctx->fd);
            delete ctx;
        }

        // --- Default Handlers ---

        void default_read(int fd) {
            // Read until EAGAIN
            char buffer[4096];
            while (true) {
                ssize_t count = read(fd, buffer, sizeof(buffer));
                if (count == -1) {
                    if (errno == EAGAIN) break;
                    // Error
                    return;
                } else if (count == 0) {
                    // EOF
                    return;
                }

                // Process Data (Echo for now)
                write(fd, buffer, count);
            }

            // Re-arm
            struct epoll_event ev;
            ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP | EPOLLONESHOT;
            // Need pointer to ctx... architecture flaw in this simplified snippet.
            // In prod, pass ctx to read handler.
        }
    };

} // namespace net
} // namespace aion

#endif // AION_NET_EPOLL_H
