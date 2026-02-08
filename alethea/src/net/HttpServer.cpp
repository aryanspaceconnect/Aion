#include "HttpServer.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>
#include <sstream>
#include <fstream>

namespace Alethea {

HttpServer::HttpServer(int port) {
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY; // Bind to 0.0.0.0 for now, ideally 127.0.0.1 for local
    addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        return;
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
    }
}

HttpServer::~HttpServer() {
    stop();
    close(server_fd);
}

void HttpServer::start() {
    running = true;
    server_thread = std::thread(&HttpServer::loop, this);
    std::cout << "[HttpServer] Listening on port 8080..." << std::endl;
}

void HttpServer::stop() {
    running = false;
    if (server_thread.joinable()) server_thread.detach(); // detach to allow quick exit, or join if graceful
    // shutdown(server_fd, SHUT_RDWR); // Wake up accept
}

void HttpServer::add_route(const std::string& method, const std::string& path, RequestHandler handler) {
    std::lock_guard<std::mutex> lock(routes_mutex);
    routes[method][path] = handler;
}

void HttpServer::loop() {
    while (running) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);

        if (client_fd < 0) {
            if (running) perror("accept failed");
            continue;
        }

        // Handle in detached thread for concurrency
        std::thread([this, client_fd]() {
            handle_client(client_fd);
        }).detach();
    }
}

void HttpServer::handle_client(int client_fd) {
    char buffer[4096];
    int n = read(client_fd, buffer, sizeof(buffer));
    if (n <= 0) {
        close(client_fd);
        return;
    }

    using namespace aion::net;
    HttpRequest req;
    int parsed = HttpParser::parse_request(buffer, n, req);

    HttpResponse res;
    if (parsed < 0) {
        res.status_code = 400;
        res.status_msg = "Bad Request";
    } else {
        bool handled = false;
        {
            std::lock_guard<std::mutex> lock(routes_mutex);
            if (routes.count(req.method) && routes[req.method].count(req.path)) {
                res = routes[req.method][req.path](req);
                handled = true;
            }
        }

        if (!handled) {
            // Serve static files from alethea/dashboard
            std::string file_path = "alethea/dashboard" + req.path;
            if (req.path == "/") file_path += "index.html";

            std::ifstream f(file_path, std::ios::binary);
            if (f) {
                std::stringstream buffer;
                buffer << f.rdbuf();
                res.body = buffer.str();
                res.status_code = 200;
                res.status_msg = "OK";
                // Simple MIME types
                if (file_path.ends_with(".html")) res.headers.push_back({"Content-Type", "text/html"});
                else if (file_path.ends_with(".css")) res.headers.push_back({"Content-Type", "text/css"});
                else if (file_path.ends_with(".js")) res.headers.push_back({"Content-Type", "application/javascript"});
            } else {
                res.status_code = 404;
                res.status_msg = "Not Found";
                res.body = "{\"error\": \"Route not found\"}";
            }
        }
    }

    std::string s = res.serialize();
    write(client_fd, s.c_str(), s.length());
    close(client_fd);
}

}
