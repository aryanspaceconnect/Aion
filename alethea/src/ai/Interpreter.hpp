#pragma once
#include <string>
#include <functional>
#include <iostream>
#include <vector>
#include <sstream>

namespace Alethea {
namespace AI {

// Mock AI Logic for MVP
// In a real system, this would call an LLM (local GGUF or API)

struct AICommand {
    std::string action;
    std::string param;
};

class CommandInterpreter {
public:
    static AICommand parse(const std::string& input) {
        AICommand cmd;
        std::string lower_input = input;
        for(auto& c : lower_input) c = tolower(c);

        if (lower_input.find("crawl") != std::string::npos || lower_input.find("fetch") != std::string::npos) {
            cmd.action = "CRAWL";
            // extract url naive
            size_t http_pos = lower_input.find("http");
            if (http_pos != std::string::npos) {
                size_t end_pos = lower_input.find(' ', http_pos);
                cmd.param = input.substr(http_pos, end_pos - http_pos);
            }
        } else if (lower_input.find("stop") != std::string::npos) {
            cmd.action = "STOP";
        } else {
            cmd.action = "UNKNOWN";
        }
        return cmd;
    }
};

}
}
