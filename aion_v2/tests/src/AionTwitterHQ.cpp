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

    Aletheia::HyperCubeIndex user_index;
    Aletheia::HyperCubeIndex tweet_index;
    Aletheia::HyperCubeIndex interaction_index;

    HQMetrics metrics;

public:
    TwitterHQEngine() : disk("."), cache(&disk, &allocator),
                        user_index(10), tweet_index(10), interaction_index(10) {
        std::cout << "[TwitterHQ] AION v4 Initialized. Ready for Global Traffic." << std::endl;
    }

    HQMetrics& get_metrics() { return metrics; }

    uint64_t post_tweet(int user_id, int tweet_id, const std::string& content) {
        auto start = std::chrono::high_resolution_clock::now();

        // Use Guest Token for standard user ops (Access to Regions 1,2,3)
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = user_id;

        uint64_t page_id = tweet_id;
        uint8_t* page = cache.get_page(1, page_id, token);

        std::string payload = "TWEET|U:" + std::to_string(user_id) + "|" + content;
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        std::vector<uint64_t> dims(10, tweet_id);
        tweet_index.insert(dims, "t"+std::to_string(tweet_id), page_id);

        Sys::await_io_sim(1);
        metrics.tweets++;
        metrics.record(dur(start));
        return page_id;
    }

    void like_tweet(int user_id, int tweet_id) {
        auto start = std::chrono::high_resolution_clock::now();
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = user_id;

        uint64_t edge_id = (tweet_id * 10000) + user_id;
        uint8_t* page = cache.get_page(2, edge_id, token);

        std::string payload = "LIKE|U:" + std::to_string(user_id) + "->T:" + std::to_string(tweet_id);
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(2, edge_id);

        Sys::await_io_sim(1);
        metrics.likes++;
        metrics.record(dur(start));
    }

    void reply_to_tweet(int user_id, int parent_tweet_id, int new_tweet_id, const std::string& content) {
        auto start = std::chrono::high_resolution_clock::now();
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = user_id;

        uint64_t page_id = new_tweet_id;
        uint8_t* page = cache.get_page(1, page_id, token);

        std::string payload = "REPLY|P:" + std::to_string(parent_tweet_id) + "|U:" + std::to_string(user_id) + "|" + content;
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        cache.get_page(1, parent_tweet_id, token);

        Sys::await_io_sim(1);
        metrics.replies++;
        metrics.record(dur(start));
    }

    void repost_tweet(int user_id, int original_tweet_id, int repost_id) {
        auto start = std::chrono::high_resolution_clock::now();
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = user_id;

        uint64_t page_id = repost_id;
        uint8_t* page = cache.get_page(1, page_id, token);

        std::string payload = "RT|U:" + std::to_string(user_id) + "->T:" + std::to_string(original_tweet_id);
        std::memcpy(page, payload.c_str(), std::min(payload.size(), (size_t)4096));
        cache.mark_dirty(1, page_id);

        cache.get_page(1, original_tweet_id, token);
        metrics.hot_page_hits++;

        Sys::await_io_sim(1);
        metrics.reposts++;
        metrics.record(dur(start));
    }

    void view_thread(int root_tweet_id) {
        auto start = std::chrono::high_resolution_clock::now();
        auto token = Aletheia::AuthToken::Guest(); // Viewing is public

        uint8_t* root = cache.get_page(1, root_tweet_id, token);

        for(int i=1; i<=5; i++) {
             cache.get_page(1, root_tweet_id + i, token);
             Sys::await_io_sim(1);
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
            int tid = (user_id * 1000) + rand() % 1000;
            engine->post_tweet(user_id, tid, "Just setting up my Aion.");
        } else if (roll < 5) {
            int tid = (user_id * 1000) + rand() % 1000;
            engine->reply_to_tweet(user_id, global_viral_tweet_id, tid, "Huge if true!");
        } else if (roll < 10) {
            int tid = (user_id * 1000) + rand() % 1000;
            engine->repost_tweet(user_id, global_viral_tweet_id, tid);
        } else if (roll < 25) {
            engine->like_tweet(user_id, global_viral_tweet_id);
        } else {
            engine->view_thread(global_viral_tweet_id);
        }
    }
};

} // namespace Sim
} // namespace Aion

int main() {
    Aion::Sim::TwitterHQEngine engine;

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
                Aion::Sys::yield_thought();
            }
            completed_users++;
        });
    }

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
