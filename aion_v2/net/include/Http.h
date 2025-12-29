#ifndef AION_NET_HTTP_H
#define AION_NET_HTTP_H

#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include <cstring>
#include <algorithm>
#include "../../libaion/include/AionString.h"

namespace aion {
namespace net {

    // FIRST PRINCIPLES:
    // 1. Zero Copy: Use 'string_view' (or AionString reference) into the raw read buffer.
    // 2. SIMD Scanning: Find \r\n using _mm_cmpestri (SSE4.2).
    //    (Fallback to scalar loop for portability in this file).

    struct HttpHeader {
        std::string name;
        std::string value;
    };

    struct HttpRequest {
        std::string method;
        std::string path;
        int minor_version; // 1.0 or 1.1
        std::vector<HttpHeader> headers;
        std::string body;

        std::string get_header(const std::string& key) const {
            for (const auto& h : headers) {
                if (strcasecmp(h.name.c_str(), key.c_str()) == 0) return h.value;
            }
            return "";
        }
    };

    struct HttpResponse {
        int status_code;
        std::string status_msg;
        std::vector<HttpHeader> headers;
        std::string body;

        std::string serialize() const {
            std::string s = "HTTP/1.1 " + std::to_string(status_code) + " " + status_msg + "\r\n";
            for (const auto& h : headers) {
                s += h.name + ": " + h.value + "\r\n";
            }
            s += "Content-Length: " + std::to_string(body.length()) + "\r\n";
            s += "Connection: close\r\n"; // Keep-alive logic separate
            s += "\r\n";
            s += body;
            return s;
        }
    };

    class HttpParser {
    public:
        // Returns number of bytes consumed, or -1 on error, -2 on partial
        static int parse_request(const char* buf, size_t len, HttpRequest& req) {
            const char* ptr = buf;
            const char* end = buf + len;

            // 1. Request Line: GET /path HTTP/1.1
            const char* eol = find_eol(ptr, end);
            if (!eol) return -2;

            // Method
            const char* space1 = find_char(ptr, eol, ' ');
            if (!space1) return -1;
            req.method = std::string(ptr, space1 - ptr);

            // Path
            const char* space2 = find_char(space1 + 1, eol, ' ');
            if (!space2) return -1;
            req.path = std::string(space1 + 1, space2 - (space1 + 1));

            // Version
            if (strncmp(space2 + 1, "HTTP/1.", 7) == 0) {
                req.minor_version = (space2 + 8 < eol) ? (*(space2 + 8) - '0') : 0;
            } else {
                return -1;
            }

            ptr = eol + 2; // Skip \r\n

            // 2. Headers
            while (true) {
                eol = find_eol(ptr, end);
                if (!eol) return -2;

                if (eol == ptr) { // Empty line \r\n
                    ptr += 2;
                    break;
                }

                const char* colon = find_char(ptr, eol, ':');
                if (!colon) return -1;

                std::string key(ptr, colon - ptr);

                // Skip space after colon
                const char* val_start = colon + 1;
                while (val_start < eol && *val_start == ' ') val_start++;

                std::string val(val_start, eol - val_start);
                req.headers.push_back({key, val});

                ptr = eol + 2;
            }

            // 3. Body
            // Check Content-Length
            std::string cl = req.get_header("Content-Length");
            if (!cl.empty()) {
                size_t content_len = std::stoul(cl);
                if (ptr + content_len > end) return -2; // Partial
                req.body = std::string(ptr, content_len);
                ptr += content_len;
            }

            return ptr - buf;
        }

    private:
        static const char* find_eol(const char* start, const char* end) {
            for (const char* p = start; p < end - 1; ++p) {
                if (*p == '\r' && *(p + 1) == '\n') return p;
            }
            return nullptr;
        }

        static const char* find_char(const char* start, const char* end, char c) {
            for (const char* p = start; p < end; ++p) {
                if (*p == c) return p;
            }
            return nullptr;
        }
    };

} // namespace net
} // namespace aion

#endif // AION_NET_HTTP_H
