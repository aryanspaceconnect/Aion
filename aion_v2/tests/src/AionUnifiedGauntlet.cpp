#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <chrono>
#include <cstring>
#include <algorithm>
#include <map>
#include <mutex>
#include <deque>
#include <sstream>
#include <iomanip>

// UNITY BUILD: Bringing in the entire Architecture
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../aletheia/src/PageCache.cpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"
#include "../../core/src/net/AionWire.cpp"
#include "../../core/src/net/LavaLayer.cpp"
#include "../../core/src/wasm/WasmRuntime.cpp"

namespace Aion {
namespace Unified {

// ==========================================
// METRICS ENGINE
// ==========================================
struct DeepMetrics {
    std::atomic<uint64_t> ingestion_bytes{0};
    std::atomic<uint64_t> tweets_posted{0};
    std::atomic<uint64_t> reads_performed{0};
    std::atomic<uint64_t> relationships_formed{0};
    std::atomic<uint64_t> cache_hits{0};
    std::atomic<uint64_t> cache_misses{0};
    std::atomic<uint64_t> attacks_blocked{0};
    std::atomic<uint64_t> lava_traps_triggered{0};

    void print_snapshot(int sec) {
        std::cout << "[T+" << sec << "s] "
                  << "Ingest: " << (ingestion_bytes / 1024) << "KB | "
                  << "Tweets: " << tweets_posted << " | "
                  << "Reads: " << reads_performed << " | "
                  << "Defended: " << attacks_blocked
                  << std::endl;
    }
};

// ==========================================
// THE SOCIAL ENGINE (Blue Team)
// ==========================================
class SocialMatrix {
private:
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager disk;
    Aletheia::PageCache cache;
    Aletheia::HyperCubeIndex index;
    DeepMetrics& metrics;

public:
    SocialMatrix(DeepMetrics& m) : disk("."), cache(&disk, &allocator), index(10), metrics(m) {
        // Setup initial state
        std::cout << "[Matrix] Initializing Social Graph Substrate..." << std::endl;
    }

    void user_action(int user_id) {
        // 1. Authenticate (Simulation)
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = user_id;

        // 2. Post Tweet (Ingestion)
        {
            uint64_t tweet_id = rand() % 1000000;
            uint8_t* page = cache.get_page(1, tweet_id, token); // Region 1: Content
            if (page) {
                std::string content = "Unified Gauntlet Tweet " + std::to_string(tweet_id);
                std::memcpy(page, content.c_str(), std::min(content.size(), (size_t)4096));
                cache.mark_dirty(1, tweet_id);

                // Indexing
                std::vector<uint64_t> dims(10, user_id);
                index.insert(dims, "t"+std::to_string(tweet_id), tweet_id);

                metrics.tweets_posted++;
                metrics.ingestion_bytes += content.size();
            }
        }

        // 3. Create Relationship (Graph)
        {
            uint64_t target_id = rand() % 1000;
            uint64_t edge_id = (user_id * 10000) + target_id;
            uint8_t* page = cache.get_page(2, edge_id, token); // Region 2: Graph
            if (page) {
                std::string edge = "FOLLOW:" + std::to_string(user_id) + "->" + std::to_string(target_id);
                std::memcpy(page, edge.c_str(), edge.size());
                cache.mark_dirty(2, edge_id);
                metrics.relationships_formed++;
            }
        }

        // 4. Retrieve Timeline (Read)
        {
            // Simulate reading 5 tweets
            for(int i=0; i<5; i++) {
                uint64_t read_id = rand() % 1000000;
                uint8_t* page = cache.get_page(1, read_id, token);
                if (page) metrics.cache_hits++;
                else metrics.cache_misses++; // Should verify ACL or cold
                metrics.reads_performed++;
            }
        }

        Sys::await_io_sim(1); // Simulate network/disk latency
    }

    // EXPOSE FOR HACKER
    Aletheia::PageCache& get_cache() { return cache; }
};

// ==========================================
// THE HACKER (Red Team)
// ==========================================
class RedTeam {
private:
    Net::AionWire wire;
    Defense::LavaLayer lava;
    Wasm::WasmRuntime wasm;
    SocialMatrix& target;
    DeepMetrics& metrics;

public:
    RedTeam(SocialMatrix& t, DeepMetrics& m) : target(t), metrics(m) {}

    void launch_attack_wave() {
        // Attack 1: SQL Injection (Wire Level)
        {
            std::string payload = "SELECT * FROM users"; // Malicious Text
            std::vector<uint8_t> raw(payload.begin(), payload.end());
            Net::AionPacket packet;
            if (!Net::AionWire::deserialize(raw, packet)) {
                metrics.attacks_blocked++; // Blocked by Wire
            }
        }

        // Attack 2: WASM Heap Overflow (Muscle Level)
        {
            // Malicious Bytecode: LOAD from 5000 (Heap is 4096)
            // Our simplified runtime uses uint8_t addr, so max is 255.
            // We simulate a "Logic Bomb" trying to access forbidden opcode
            std::vector<uint8_t> malware = {0xFF, 0x00}; // HALT is allowed, let's try Illegal Op 0x99
            malware[0] = 0x99;
            if (!wasm.run(malware)) {
                metrics.attacks_blocked++; // Trap caught it
            }
        }

        // Attack 3: Privilege Escalation (Core Level)
        {
            // Try to read Admin Region 0 with Guest Token
            auto guest_token = Aletheia::AuthToken::Guest();
            uint8_t* page = target.get_cache().get_page(0, 0, guest_token);
            if (page == nullptr) {
                metrics.attacks_blocked++; // ACL Blocked it
            } else {
                std::cerr << "[CRITICAL] HACK SUCCESSFUL! ACL BYPASSED!" << std::endl;
                exit(1);
            }
        }

        // Attack 4: Lava Layer Trigger (Recon)
        {
            Defense::ClientRequest req;
            req.page_id = 10; // Multiple of 10
            req.is_new_session = true;
            req.frequency = 200; // High freq

            if (lava.is_suspicious(req)) {
                auto radioactive = lava.generate_lava();
                metrics.lava_traps_triggered++;
                metrics.attacks_blocked++;
            }
        }
    }
};

// ==========================================
// THE GAUNTLET (Master Controller)
// ==========================================
class Gauntlet {
public:
    static void Run() {
        std::cout << "\n[AION UNIFIED GAUNTLET] Initializing 60s Stress & Penetration Test..." << std::endl;

        DeepMetrics metrics;
        SocialMatrix matrix(metrics);
        RedTeam hacker(matrix, metrics);

        std::atomic<bool> running{true};

        // 1. Spawn 500 User Fibers (The Social Graph)
        for(int i=0; i<500; i++) {
            Sys::spawn_thought([i, &matrix, &running](){
                while(running) {
                    matrix.user_action(i);
                    Sys::yield_thought();
                }
            });
        }

        // 2. Spawn Hacker Fiber (The Nemesis)
        // Runs every ~100ms virtual time
        Sys::spawn_thought([&hacker, &running](){
            while(running) {
                hacker.launch_attack_wave();
                Sys::await_io_sim(10); // Wait bit
            }
        });

        // 3. Start Scheduler in Background
        std::thread engine_thread([](){
            Sys::get_scheduler().run();
        });

        // 4. Main Thread: Monitor & Clock (60 Seconds)
        auto start_time = std::chrono::steady_clock::now();
        int seconds_elapsed = 0;

        while(seconds_elapsed < 60) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            seconds_elapsed++;
            metrics.print_snapshot(seconds_elapsed);
        }

        std::cout << "[Gauntlet] Stopping Simulation..." << std::endl;
        running = false;
        Sys::get_scheduler().shutdown();
        engine_thread.join();

        std::cout << "[Gauntlet] Test Complete." << std::endl;
    }
};

} // Unified
} // Aion

int main() {
    Aion::Unified::Gauntlet::Run();
    return 0;
}
