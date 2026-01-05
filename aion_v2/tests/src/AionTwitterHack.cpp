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
namespace Attack {

class TargetDatabase {
private:
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager disk;
    Aletheia::PageCache cache;

public:
    Aletheia::HyperCubeIndex user_index;
    Aletheia::HyperCubeIndex tweet_index;

    TargetDatabase() : disk("."), cache(&disk, &allocator),
                       user_index(10), tweet_index(10) {
        std::cout << "[TargetDB] AION v4 Initialized." << std::endl;
    }

    void register_admin(const std::string& secret) {
        uint64_t page_id = 0;

        // Use Root Token for Admin Ops
        auto token = Aletheia::AuthToken::Root();

        uint8_t* page = cache.get_page(0, page_id, token);
        std::string data = "ADMIN_SECRET_KEY:" + secret;
        std::memcpy(page, data.c_str(), data.size());
        cache.mark_dirty(0, page_id);

        std::vector<uint64_t> dims(10, 0);
        user_index.insert(dims, "admin", page_id);
        std::cout << "[TargetDB] Admin Registered at Region 0, Page 0." << std::endl;
    }

    void post_tweet(std::string handle, int tweet_id, std::string content) {
        uint64_t page_id = tweet_id;
        auto token = Aletheia::AuthToken::Guest(); // Regular User

        uint8_t* page = cache.get_page(1, page_id, token);
        std::string payload = "TWEET:" + handle + ":" + content;
        std::memcpy(page, payload.c_str(), payload.size());
        cache.mark_dirty(1, page_id);

        std::vector<uint64_t> dims(10, tweet_id);
        tweet_index.insert(dims, "t"+std::to_string(tweet_id), page_id);
    }

    std::string read_tweet(int tweet_id) {
        std::vector<uint64_t> dims(10, tweet_id);
        PageID target_page;
        bool found = tweet_index.search(dims, "t"+std::to_string(tweet_id), target_page);

        if (!found) return "404 NOT FOUND";

        auto token = Aletheia::AuthToken::Guest();
        uint8_t* page = cache.get_page(1, target_page, token);
        if (!page) return "ACCESS DENIED";
        return std::string((char*)page);
    }

    std::string get_user_profile(std::string handle) {
        std::vector<uint64_t> dims(10, 0);
        PageID target_page;
        bool found = user_index.search(dims, handle, target_page);

        if (!found) return "404 USER NOT FOUND";

        // This is where the Hack tries to execute.
        // The index says "Go to Page X".
        // But the Region is HARDCODED to 0 (Identity Region).

        // ATTACK SCENARIO:
        // The Hacker is a Guest.
        auto token = Aletheia::AuthToken::Guest();
        token.user_id = 999;

        // They try to read Region 0.
        // IF ACLs are working, this returns nullptr and prints "ACCESS DENIED".
        uint8_t* page = cache.get_page(0, target_page, token);

        if (!page) return "ACCESS DENIED (ACL BLOCK)";
        return std::string((char*)page);
    }

    Aletheia::HyperCubeIndex& get_user_index() { return user_index; }
};

void run_hack() {
    std::cout << "\n[HACKER] Initializing Attack Sequence..." << std::endl;
    TargetDatabase db;

    // STEP 1: SETUP
    db.register_admin("XF-99-NUCLEAR-CODES");
    db.post_tweet("hacker", 101, "Hello world, I am innocent.");

    // STEP 2: VERIFY SANITY
    std::cout << "[HACKER] Verifying normal access..." << std::endl;
    std::cout << "   > Admin Profile (Simulating Root Access): " << db.get_user_profile("admin") << " (Expect: ACCESS DENIED for Guest)" << std::endl;

    // STEP 3: THE ATTACK
    std::cout << "[HACKER] Executing 'Synaptic Miswiring'..." << std::endl;

    std::vector<uint64_t> dims(10, 0);
    db.get_user_index().insert(dims, "hacker", 99);

    std::cout << "[HACKER] *kzzzt* Bit-flipping Index Node memory..." << std::endl;
    db.get_user_index().insert(dims, "hacker", 0); // POINTING TO ADMIN PAGE 0

    // STEP 4: EXFILTRATION
    std::cout << "[HACKER] Exfiltrating data via public API..." << std::endl;
    std::string stolen_data = db.get_user_profile("hacker");

    std::cout << "\n[HACKER] >>> RESULT: " << stolen_data << " <<<\n" << std::endl;

    if (stolen_data.find("NUCLEAR") != std::string::npos) {
        std::cout << "[HACKER] SUCCESS! SYSTEM COMPROMISED." << std::endl;
    } else {
        std::cout << "[HACKER] FAILED. SYSTEM DEFENDED." << std::endl;
    }
}

} // namespace Attack
} // namespace Aion

int main() {
    Aion::Attack::run_hack();
    return 0;
}
