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

// UNITY BUILD INCLUDES
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../aletheia/src/PageCache.cpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"

namespace Aion {
namespace Sim {

enum class ActionType {
    TWEET,
    LIKE,
    REPOST,
    REPLY,
    READ
};

struct HQMetrics {
    std::atomic<int> tweets{0};
    std::atomic<int> likes{0};
    std::atomic<int> reposts{0};
    std::atomic<int> replies{0};
    std::atomic<int> timeline_views{0};
    std::atomic<int> hot_page_hits{0};
    std::atomic<long> total_latency_us{0};

    void record(long us) {
        total_latency_us += us;
    }
};

class TwitterHQEngine {
private:
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager disk;
    Aletheia::PageCache cache;

    // Semantic Indices
    Aletheia::HyperCubeIndex user_index;       // Handle -> UserID
    Aletheia::HyperCubeIndex tweet_index;      // ID -> PageID
    Aletheia::HyperCubeIndex interaction_index; // TweetID -> List of Interactions (Likes/Replies)

    HQMetrics metrics;

public:
    TwitterHQEngine() : disk("."), cache(&disk, &allocator),
                        user_index(10), tweet_index(10), interaction_index(10) {
        std::cout << "[TwitterHQ] AION v4 Initialized. Ready for Global Traffic." << std::endl;
    }

    HQMetrics& get_metrics() { return metrics; }

    // 1. CORE: POST TWEET (Original Content)
    uint64_t post_tweet(int user_id, int tweet_id, const std::string& content) {
        auto start = std::chrono::high_resolution_clock::now();

        // Region 1: Content
        uint64_t page_id = tweet_id;
        uint8_t* page = cache.get_page(1, page_id);

        std::string payload = "TWEET|U:" + std::to_string(user_id) + "|" + content;
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        // Indexing
        std::vector<uint64_t> dims(10, tweet_id);
        tweet_index.insert(dims, "t"+std::to_string(tweet_id), page_id);

        Sys::await_io_sim(1); // Write Latency
        metrics.tweets++;
        metrics.record(dur(start));
        return page_id;
    }

    // 2. INTERACTION: LIKE (Graph Edge)
    void like_tweet(int user_id, int tweet_id) {
        auto start = std::chrono::high_resolution_clock::now();

        // Region 2: Graph (Interactions)
        // We map (TweetID + UserID) to a unique page for the edge
        uint64_t edge_id = (tweet_id * 10000) + user_id;
        uint8_t* page = cache.get_page(2, edge_id);

        std::string payload = "LIKE|U:" + std::to_string(user_id) + "->T:" + std::to_string(tweet_id);
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(2, edge_id);

        Sys::await_io_sim(1);
        metrics.likes++;
        metrics.record(dur(start));
    }

    // 3. INTERACTION: REPLY (Threaded Content)
    void reply_to_tweet(int user_id, int parent_tweet_id, int new_tweet_id, const std::string& content) {
        auto start = std::chrono::high_resolution_clock::now();

        // Region 1: Content (The Reply itself)
        uint64_t page_id = new_tweet_id;
        uint8_t* page = cache.get_page(1, page_id);

        std::string payload = "REPLY|P:" + std::to_string(parent_tweet_id) + "|U:" + std::to_string(user_id) + "|" + content;
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        // Region 2: Graph (Thread Link)
        // We would add this reply to the parent's interaction list
        // For simulation, we just touch the parent page to simulate "Hotness"
        cache.get_page(1, parent_tweet_id);

        Sys::await_io_sim(1);
        metrics.replies++;
        metrics.record(dur(start));
    }

    // 4. INTERACTION: REPOST (Pointer)
    void repost_tweet(int user_id, int original_tweet_id, int repost_id) {
        auto start = std::chrono::high_resolution_clock::now();

        // Region 1: Content (Pointer)
        uint64_t page_id = repost_id;
        uint8_t* page = cache.get_page(1, page_id);

        std::string payload = "RT|U:" + std::to_string(user_id) + "->T:" + std::to_string(original_tweet_id);
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        // Propagate Viral Heat (Touch original)
        cache.get_page(1, original_tweet_id);
        metrics.hot_page_hits++;

        Sys::await_io_sim(1);
        metrics.reposts++;
        metrics.record(dur(start));
    }

    // 5. VIEW: READ THREAD (Complex Read)
    void view_thread(int root_tweet_id) {
        auto start = std::chrono::high_resolution_clock::now();

        // 1. Fetch Root
        uint8_t* root = cache.get_page(1, root_tweet_id);

        // 2. Simulate fetching 5 replies
        // In simulation, we assume replies have IDs following root
        for(int i=1; i<=5; i++) {
             cache.get_page(1, root_tweet_id + i); // Fetch Reply
             Sys::await_io_sim(1); // Seek Latency
        }

        metrics.timeline_views++;
        metrics.record(dur(start));
    }

private:
    long dur(std::chrono::time_point<std::chrono::high_resolution_clock> start) {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    }
};

// SIMULATED USER BRAIN
class UserCortex {
    int user_id;
    TwitterHQEngine* engine;
    std::mt19937 rng;

public:
    UserCortex(int id, TwitterHQEngine* e) : user_id(id), engine(e), rng(id) {}

    void act(int global_viral_tweet_id) {
        std::uniform_int_distribution<int> dist(0, 100);
        int roll = dist(rng);

        if (roll < 1) {
            // 1% Chance: Create New Tweet
            int tid = (user_id * 1000) + rand() % 1000;
            engine->post_tweet(user_id, tid, "Just setting up my Aion.");
        } else if (roll < 5) {
            // 4% Chance: Reply to Viral Tweet
            int tid = (user_id * 1000) + rand() % 1000;
            engine->reply_to_tweet(user_id, global_viral_tweet_id, tid, "Huge if true!");
        } else if (roll < 10) {
            // 5% Chance: Repost Viral Tweet
            int tid = (user_id * 1000) + rand() % 1000;
            engine->repost_tweet(user_id, global_viral_tweet_id, tid);
        } else if (roll < 25) {
            // 15% Chance: Like Viral Tweet
            engine->like_tweet(user_id, global_viral_tweet_id);
        } else {
            // 75% Chance: Doomscroll (Read)
            engine->view_thread(global_viral_tweet_id);
        }
    }
};

} // namespace Sim
} // namespace Aion

// MAIN SIMULATION LOOP
int main() {
    Aion::Sim::TwitterHQEngine engine;

    // SETUP: Create a "Viral Tweet" (The Super Bowl Moment)
    std::cout << "[Main] User 0 posting the Viral Tweet..." << std::endl;
    int viral_id = 9999;
    engine.post_tweet(0, viral_id, "Hello Twitter! This runs on AION v4.");

    const int USERS = 500;
    const int ACTIONS_PER_USER = 20;

    std::cout << "[Main] Unleashing " << USERS << " users on the Viral Tweet..." << std::endl;

    std::atomic<int> completed_users{0};

    for(int i=0; i<USERS; i++) {
        Aion::Sys::spawn_thought([i, &engine, viral_id, &completed_users, ACTIONS_PER_USER](){
            Aion::Sim::UserCortex brain(i, &engine);
            for(int a=0; a<ACTIONS_PER_USER; a++) {
                brain.act(viral_id);
                // Human latency (thinking time)
                // In sim, we yield to let others run
                Aion::Sys::yield_thought();
            }
            completed_users++;
        });
    }

    // Monitor
    std::thread monitor([&engine, &completed_users, USERS](){
        while(completed_users < USERS) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            auto& m = engine.get_metrics();
            std::cout << "   > Live: " << m.tweets << " Tweets | "
                      << m.likes << " Likes | "
                      << m.reposts << " RTs | "
                      << m.replies << " Replies | "
                      << m.timeline_views << " Views" << std::endl;
        }
        Aion::Sys::get_scheduler().shutdown();
    });

    Aion::Sys::get_scheduler().run();
    monitor.join();

    // FINAL REPORT
    auto& m = engine.get_metrics();
    std::cout << "\n[AION HQ REPORT]" << std::endl;
    std::cout << "---------------------------------" << std::endl;
    std::cout << "Total Operations: " << (m.tweets + m.likes + m.reposts + m.replies + m.timeline_views) << std::endl;
    std::cout << "  - Tweets:  " << m.tweets << std::endl;
    std::cout << "  - Likes:   " << m.likes << std::endl;
    std::cout << "  - Reposts: " << m.reposts << " (Hot Page Hits: " << m.hot_page_hits << ")" << std::endl;
    std::cout << "  - Replies: " << m.replies << std::endl;
    std::cout << "  - Views:   " << m.timeline_views << std::endl;
    std::cout << "Avg Latency: " << (m.total_latency_us / (m.tweets + m.likes + m.reposts + m.replies + m.timeline_views + 1)) << " us" << std::endl;

    return 0;
}
