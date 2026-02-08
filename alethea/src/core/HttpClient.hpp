#pragma once
#include <string>
#include <iostream>
#include <sstream>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <cstring>
#include "../../../aion_v2/net/include/Http.h"

namespace Alethea {

class HttpClient {
public:
    static std::string get(const std::string& host, const std::string& path) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) return "";

        struct hostent* server = gethostbyname(host.c_str());
        if (!server) {
            close(sock);
            return "";
        }

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        memcpy(&addr.sin_addr.s_addr, server->h_addr, server->h_length);
        addr.sin_port = htons(80); // HTTP only for Phase 5 MVP

        if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            close(sock);
            return "";
        }

        std::string req = "GET " + path + " HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\n\r\n";
        send(sock, req.c_str(), req.length(), 0);

        std::string response;
        char buffer[4096];
        while (true) {
            int n = recv(sock, buffer, sizeof(buffer), 0);
            if (n <= 0) break;
            response.append(buffer, n);
        }
        close(sock);

        // Naive body extraction
        size_t body_pos = response.find("\r\n\r\n");
        if (body_pos != std::string::npos) {
            return response.substr(body_pos + 4);
        }
        return "";
    }
};

}
