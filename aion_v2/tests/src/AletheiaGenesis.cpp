#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <thread>
#include <iomanip>
#include <fstream>
#include <sstream>

#include "../../aletheia/include/PageManager.h"
#include "../../aletheia/include/SlottedPage.h"
#include "../../aletheia/include/Transaction.h"
#include "../../aletheia/include/HashIndex.h"
#include "../../libaion/include/AionString.h"

using namespace aion;
using namespace aion::storage;

// --- Synthetic Data Generators ---

class Generator {
    std::mt19937 rng;
public:
    Generator() : rng(std::random_device{}()) {}

    std::string random_string(size_t len) {
        const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        std::string res;
        res.resize(len);
        for (size_t i = 0; i < len; ++i) res[i] = charset[rng() % 62];
        return res;
    }

    std::string generate_html(int id) {
        std::stringstream ss;
        ss << "<!DOCTYPE html><html><head><title>Page " << id << "</title></head>"
           << "<body><div id='content' class='wrapper'>"
           << "<h1>Title " << random_string(10) << "</h1>"
           << "<p>" << random_string(500) << "</p>"
           << "<ul>";
        for(int i=0; i<5; ++i) ss << "<li>Item " << i << ": " << random_string(20) << "</li>";
        ss << "</ul></div></body></html>";
        return ss.str();
    }

    std::string generate_json(int id) {
        std::stringstream ss;
        ss << "{ \"id\": " << id << ", \"user\": \"" << random_string(8) << "\", "
           << "\"metadata\": { \"ip\": \"192.168.1." << (id % 255) << "\", \"active\": true }, "
           << "\"tags\": [\"tech\", \"ai\", \"database\"], "
           << "\"payload\": \"" << random_string(200) << "\" }";
        return ss.str();
    }

    std::string generate_log_entry(int id) {
        auto now = std::chrono::system_clock::now().time_since_epoch().count();
        std::stringstream ss;
        ss << "[" << now << "] [INFO] [Thread-" << (id%8) << "] "
           << "Processed request " << random_string(12) << " latency=" << (rng()%100) << "ms";
        return ss.str();
    }

    std::vector<uint8_t> generate_vector_embedding() {
        // 128-dim float vector as raw bytes
        std::vector<float> vec(128);
        for(int i=0; i<128; ++i) vec[i] = (float)(rng() % 1000) / 1000.0f;

        std::vector<uint8_t> bytes(128 * sizeof(float));
        std::memcpy(bytes.data(), vec.data(), bytes.size());
        return bytes;
    }

    std::string generate_binary_image(int id) {
        // Fake PNG Header + Random Noise
        std::string s;
        s += "\x89PNG\r\n\x1a\n";
        s += random_string(1024); // 1KB thumbnail
        return s;
    }

    std::string generate_geospatial(int id) {
        double lat = (double)(rng() % 18000) / 100.0 - 90.0;
        double lon = (double)(rng() % 36000) / 100.0 - 180.0;
        std::stringstream ss;
        ss << "POINT(" << lon << " " << lat << ")";
        return ss.str();
    }

    std::string generate_financial_tick(int id) {
        std::stringstream ss;
        ss << "AAPL," << (150.0 + (rng()%1000)/100.0) << "," << (rng()%10000);
        return ss.str();
    }

    std::string generate_graph_edge(int id) {
        std::stringstream ss;
        ss << "SRC:" << (rng() % 10000) << "->DST:" << (rng() % 10000) << "|W:" << (rng()%100)/100.0;
        return ss.str();
    }

    std::string generate_user_profile(int id) {
        std::stringstream ss;
        ss << "User: " << random_string(10) << " | Email: " << random_string(5) << "@test.com | Bio: " << random_string(50);
        return ss.str();
    }

    std::string generate_crypto_tx(int id) {
        std::stringstream ss;
        ss << "0x" << random_string(40) << " -> 0x" << random_string(40) << " : " << (rng()%1000) << " ETH";
        return ss.str();
    }
};

void run_genesis(const std::string& db_name, int count_per_type) {
    std::cout << "\n=== ALETHEIA GENESIS INGESTION START ===\n";
    std::cout << "Target: " << db_name << "\n";
    std::cout << "Batch Size: " << count_per_type << " per type (Total: " << count_per_type * 10 << ")\n";

    // 1. Initialize Engine
    system(("rm -f " + db_name).c_str());
    PageManager pm(db_name, 5000); // 5000 Pages Pool (~20MB)
    HashIndex profile_index(pm); // Dendritic Index

    pm.start_vacuum(); // Synaptic Pruning Active

    Generator gen;

    // Track stats
    size_t total_bytes = 0;
    auto start_time = std::chrono::high_resolution_clock::now();

    // 2. Define Types
    std::vector<std::pair<std::string, std::function<std::string(int)>>> tasks = {
        {"HTML Document", [&](int i) { return gen.generate_html(i); }},
        {"JSON Record", [&](int i) { return gen.generate_json(i); }},
        {"SysLog Entry", [&](int i) { return gen.generate_log_entry(i); }},
        {"Vector Embed", [&](int i) {
            auto v = gen.generate_vector_embedding();
            return std::string((char*)v.data(), v.size());
        }},
        {"Binary Image", [&](int i) { return gen.generate_binary_image(i); }},
        {"Geospatial", [&](int i) { return gen.generate_geospatial(i); }},
        {"Financial Tick", [&](int i) { return gen.generate_financial_tick(i); }},
        {"Graph Edge", [&](int i) { return gen.generate_graph_edge(i); }},
        {"User Profile", [&](int i) { return gen.generate_user_profile(i); }},
        {"Crypto Tx", [&](int i) { return gen.generate_crypto_tx(i); }}
    };

    // 3. Execution Loop
    PageID current_page = pm.allocatePage();

    for (auto& task : tasks) {
        std::cout << "[Ingest] " << std::left << std::setw(15) << task.first << " ... ";

        int pages_used = 0;
        size_t bytes_ingested = 0;

        Frame& frame = pm.fetchPage(current_page);
        SlottedPage* page = new SlottedPage(frame.data); // Overlay
        page->init(current_page); // Reset for purity of test per type? No, continuous append.

        // Actually, let's alloc a NEW page chain for each type to measure cleanly
        pm.unpinPage(current_page, true);
        current_page = pm.allocatePage();
        Frame& type_frame = pm.fetchPage(current_page);
        SlottedPage* type_page = new SlottedPage(type_frame.data);
        type_page->init(current_page);

        for(int i=0; i<count_per_type; ++i) {
            std::string data = task.second(i);
            bytes_ingested += data.size();

            // Insert Logic
            if (type_page->free_space() < data.size() + 4) {
                // Page Full -> Allocate New
                pm.unpinPage(current_page, true);
                delete type_page;

                current_page = pm.allocatePage();
                Frame& new_frame = pm.fetchPage(current_page);
                type_page = new SlottedPage(new_frame.data);
                type_page->init(current_page);
                pages_used++;
            }

            // Raw byte insertion
            std::vector<uint8_t> raw(data.begin(), data.end());
            type_page->insert_record(raw);

            // Index User Profiles
            if (task.first == "User Profile") {
                profile_index.insert("user_" + std::to_string(i), current_page);
            }
        }

        pm.unpinPage(current_page, true);
        delete type_page;

        total_bytes += bytes_ingested;
        std::cout << "Done. Size: " << (bytes_ingested/1024) << " KB. Pages: " << pages_used << std::endl;
    }

    // Stop Vacuum
    pm.stop_vacuum();

    auto end_time = std::chrono::high_resolution_clock::now();
    double duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    std::cout << "\n=== STATISTICS ===\n";
    std::cout << "Total Raw Data: " << (total_bytes / 1024 / 1024) << " MB\n";
    std::cout << "Total Time: " << (duration / 1000.0) << " seconds\n";
    std::cout << "Throughput: " << (total_bytes / duration) * 1000.0 / 1024.0 / 1024.0 << " MB/s\n";

    // File Size Check
    std::ifstream file(db_name, std::ios::binary | std::ios::ate);
    std::cout << "DB File Size: " << (file.tellg() / 1024 / 1024) << " MB\n";
    std::cout << "Storage Overhead: " << ((double)file.tellg() / total_bytes) << "x (Includes fragmentation & headers)\n";
}

int main() {
    try {
        // Enormous load: 5000 items per type = 50,000 records
        run_genesis("aletheia_genesis.db", 5000);
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL FAILURE: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
