#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <thread>
#include <iomanip>

// Include Core Aion i5 Components
#include "../../src/core/storage/ChronoGraph.hpp"
#include "../../src/core/scheduler/FluxScheduler.hpp"
#include "../../src/core/types/AionString.hpp"

using namespace Aion::I5;

/**
 * @brief ChronosWiki
 * A CLI tool demonstrating Time-Travel Storage.
 */
class ChronosWiki {
    Storage::ChronoStorage db;
    Scheduler::FluxScheduler sched;

public:
    void run() {
        std::cout << "=== ChronosWiki: The Immutable Database ===" << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  write <page_id> <content>  : Save a new version" << std::endl;
        std::cout << "  read <page_id>             : Read current version" << std::endl;
        std::cout << "  time_travel <id> <ts>      : Read version at timestamp" << std::endl;
        std::cout << "  now                        : Get current timestamp" << std::endl;
        std::cout << "  exit                       : Quit" << std::endl;

        std::string line;
        while (true) {
            std::cout << "\n> ";
            std::getline(std::cin, line);
            if (line == "exit") break;

            process_command(line);
        }

        sched.shutdown();
    }

private:
    void process_command(const std::string& line) {
        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "write") {
            int id;
            std::string content_part, full_content;
            ss >> id;
            while (ss >> content_part) full_content += content_part + " ";

            // Trim
            if (!full_content.empty()) full_content.pop_back();

            // Spawn a fiber to handle the write (Async)
            sched.spawn([this, id, full_content](){
                std::vector<uint8_t> data(full_content.begin(), full_content.end());
                db.write(id, data);
                std::cout << "[Async] Written Page " << id << " at T=" << db.now() << std::endl;
            });
            // We sleep briefly to let the fiber run (in a real app, the scheduler runs continuously)
            sched.run_for(std::chrono::milliseconds(100));

        } else if (cmd == "read") {
            int id;
            ss >> id;
            auto data = db.read(id);
            if (data.empty()) {
                std::cout << "Page empty." << std::endl;
            } else {
                std::string s(data.begin(), data.end());
                std::cout << "Current Content: " << s << std::endl;
            }

        } else if (cmd == "time_travel") {
            int id;
            uint64_t ts;
            ss >> id >> ts;
            auto data = db.read(id, ts);
            if (data.empty()) {
                std::cout << "No data existed at that time." << std::endl;
            } else {
                std::string s(data.begin(), data.end());
                std::cout << "Content at T=" << ts << ": " << s << std::endl;
            }

        } else if (cmd == "now") {
            std::cout << "Current Server Time: " << db.now() << std::endl;
        }
    }
};

// Need to expose a "run_once" or similar in Scheduler for this interactive CLI style
// Or we just run the scheduler in a background thread.
// Let's modify the usage pattern: Start scheduler in background.

int main() {
    ChronosWiki app;
    app.run();
    return 0;
}
