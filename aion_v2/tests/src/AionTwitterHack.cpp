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

// ==========================================
// TARGET SYSTEM (The Victim)
// ==========================================
class TargetDatabase {
private:
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager disk;
    Aletheia::PageCache cache;

    // Indices (The Weak Spot)
    // We make them public here to simulate an attacker gaining memory access
    // In a real exploit, this would be achieved via Buffer Overflow or pointer arithmetic
public:
    Aletheia::HyperCubeIndex user_index;
    Aletheia::HyperCubeIndex tweet_index;

    TargetDatabase() : disk("."), cache(&disk, &allocator),
                       user_index(10), tweet_index(10) {
        std::cout << "[TargetDB] AION v4 Initialized." << std::endl;
    }

    // NORMAL OP: REGISTER ADMIN
    void register_admin(const std::string& secret) {
        uint64_t page_id = 0; // Page 0 is always Root/Admin
        uint8_t* page = cache.get_page(0, page_id); // Region 0 (Identity)
        std::string data = "ADMIN_SECRET_KEY:" + secret;
        std::memcpy(page, data.c_str(), data.size());
        cache.mark_dirty(0, page_id);

        std::vector<uint64_t> dims(10, 0);
        user_index.insert(dims, "admin", page_id);
        std::cout << "[TargetDB] Admin Registered at Region 0, Page 0." << std::endl;
    }

    // NORMAL OP: POST TWEET
    void post_tweet(std::string handle, int tweet_id, std::string content) {
        uint64_t page_id = tweet_id;
        uint8_t* page = cache.get_page(1, page_id); // Region 1 (Content)

        std::string payload = "TWEET:" + handle + ":" + content;
        std::memcpy(page, payload.c_str(), payload.size());
        cache.mark_dirty(1, page_id);

        std::vector<uint64_t> dims(10, tweet_id);
        tweet_index.insert(dims, "t"+std::to_string(tweet_id), page_id);
    }

    // NORMAL OP: READ TWEET
    // This function blindly trusts the index.
    std::string read_tweet(int tweet_id) {
        std::vector<uint64_t> dims(10, tweet_id);
        PageID target_page;
        bool found = tweet_index.search(dims, "t"+std::to_string(tweet_id), target_page);

        if (!found) return "404 NOT FOUND";

        // VULNERABILITY: The system assumes the index points to Region 1 (Tweets)
        // But the HyperCubeIndex just gives a PageID.
        // If we can trick the system into reading from Region 0 using this PageID...

        // Wait, the PageCache requires a RegionID.
        // Let's see how the index stores data.
        // Our HyperCubeIndex only stores `uint64_t PageID`. It does NOT store RegionID.
        // The `read_tweet` function HARDCODES `cache.get_page(1, target_page)`.

        // ATTACK VECTOR REFINEMENT:
        // If `read_tweet` uses Region 1, and Admin is in Region 0... we can't read Admin using `read_tweet` DIRECTLY
        // UNLESS the `BlockManager` maps files in a way we can exploit, OR...

        // WAIT! `PageID` is just an offset.
        // If we point `read_tweet` to Page 0, it reads Region 1, Page 0.
        // That's just the first tweet, not the Admin (Region 0).

        // NEW ATTACK VECTOR: "The Trans-Regional Pointer"
        // Does the Index store the Region ID?
        // Let's look at `HyperCubeIndex.cpp`.
        // It stores `PageID`.

        // Let's look at `PageCache`.
        // `get_page(int region, uint64_t page_id)`

        // IF the application logic is:
        // `read_tweet` -> `cache.get_page(1, id)`
        // Then we are confined to Region 1.

        // BUT, what if we exploit the `HyperCubeIndex` itself?
        // Suppose the `user_index` and `tweet_index` share the same underlying memory or logic?

        // Let's try a simpler, more devastating hack: **The Identity Masquerade**.
        // We will corrupt the `user_index`.
        // When the system looks up "hacker_user", we make it point to "admin_page".
        // Then we call `get_user_profile("hacker_user")`.

        uint8_t* page = cache.get_page(1, target_page); // Normal behavior
        return std::string((char*)page);
    }

    std::string get_user_profile(std::string handle) {
        std::vector<uint64_t> dims(10, 0); // Simplified
        PageID target_page;
        bool found = user_index.search(dims, handle, target_page);

        if (!found) return "404 USER NOT FOUND";

        // Users are in Region 0
        uint8_t* page = cache.get_page(0, target_page);
        return std::string((char*)page);
    }

    // EXPOSING INTERNAL STATE FOR THE HACK SIMULATION
    Aletheia::HyperCubeIndex& get_user_index() { return user_index; }
};

// ==========================================
// THE EXPLOIT
// ==========================================
void run_hack() {
    std::cout << "\n[HACKER] Initializing Attack Sequence..." << std::endl;
    TargetDatabase db;

    // STEP 1: SETUP (Normal Operation)
    db.register_admin("XF-99-NUCLEAR-CODES");
    db.post_tweet("hacker", 101, "Hello world, I am innocent.");

    // STEP 2: VERIFY SANITY
    std::cout << "[HACKER] Verifying normal access..." << std::endl;
    std::cout << "   > Admin Profile: " << db.get_user_profile("admin") << std::endl;
    std::cout << "   > Hacker Tweet:  " << db.read_tweet(101) << std::endl;

    // STEP 3: THE ATTACK
    std::cout << "[HACKER] Executing 'Synaptic Miswiring'..." << std::endl;

    // We want to access the Admin's data (Page 0, Region 0)
    // by pretending to be the "hacker" user.
    // First, let's register the hacker properly so they have an entry.
    // Oh wait, the DB doesn't have a `register_user` method in this snippet?
    // Let's manually insert the hacker into the user index.

    std::vector<uint64_t> dims(10, 0);
    // Normally hacker is at Page 99
    db.get_user_index().insert(dims, "hacker", 99);

    std::cout << "   > Before Hack: " << db.get_user_profile("hacker") << " (Should be empty/garbage)" << std::endl;

    // NOW THE HACK:
    // We overwrite the "hacker" entry in the index to point to Page 0 (Admin).
    // In C++, since we have reference to the index, we just call insert again with the same key.
    // In a real attack, this represents modifying the B-Tree node in memory via a buffer overflow.

    std::cout << "[HACKER] *kzzzt* Bit-flipping Index Node memory..." << std::endl;
    db.get_user_index().insert(dims, "hacker", 0); // POINTING TO ADMIN PAGE 0

    // STEP 4: EXFILTRATION
    std::cout << "[HACKER] Exfiltrating data via public API..." << std::endl;
    std::string stolen_data = db.get_user_profile("hacker");

    std::cout << "\n[HACKER] >>> STOLEN DATA: " << stolen_data << " <<<\n" << std::endl;

    if (stolen_data.find("NUCLEAR") != std::string::npos) {
        std::cout << "[HACKER] SUCCESS! SYSTEM COMPROMISED." << std::endl;
    } else {
        std::cout << "[HACKER] FAILED." << std::endl;
    }
}

} // namespace Attack
} // namespace Aion

int main() {
    Aion::Attack::run_hack();
    return 0;
}
