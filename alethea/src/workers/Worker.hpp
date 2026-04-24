#pragma once
#include <thread>
#include <atomic>
#include <iostream>
#include <chrono>
#include "../service/Metrics.hpp"
#include "../core/HttpClient.hpp"
#include "../core/DocumentStore.hpp"
#include <queue>
#include <mutex>
#include <set>

namespace Alethea {

class IWorker {
protected:
    std::atomic<bool> running{false};
    std::thread worker_thread;

public:
    virtual ~IWorker() { stop(); }

    void start() {
        if (running) return;
        running = true;
        worker_thread = std::thread(&IWorker::run_loop, this);
    }

    void stop() {
        running = false;
        if (worker_thread.joinable()) {
            worker_thread.join();
        }
    }

protected:
    virtual void run_loop() = 0;
};

class CrawlerWorker : public IWorker {
    std::queue<std::string> queue;
    std::set<std::string> visited;
    std::mutex q_mutex;
    DocumentStore store{"./data/pages"};

public:
    void add_seed(const std::string& url) {
        std::lock_guard<std::mutex> lock(q_mutex);
        queue.push(url);
    }

protected:
    void run_loop() override {
        std::cout << "[Crawler] Started." << std::endl;
        MetricsManager::get().is_crawling = true;

        // Default seed if empty
        if (queue.empty()) add_seed("example.com");

        while (running) {
            std::string url;
            {
                std::lock_guard<std::mutex> lock(q_mutex);
                if (!queue.empty()) {
                    url = queue.front();
                    queue.pop();
                }
                MetricsManager::get().crawl_queue_size = queue.size();
            }

            if (!url.empty() && visited.find(url) == visited.end()) {
                visited.insert(url);
                std::cout << "[Crawler] Fetching: " << url << std::endl;

                // Fetch (Mock logic for now: assume example.com)
                // Real impl parses URL to host/path
                std::string content = HttpClient::get(url, "/");

                if (!content.empty()) {
                    store.save_document(url, content);
                    MetricsManager::get().urls_crawled++;
                } else {
                    MetricsManager::get().errors_per_minute++;
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }

        MetricsManager::get().is_crawling = false;
        std::cout << "[Crawler] Stopped." << std::endl;
    }
};

class IndexerWorker : public IWorker {
protected:
    void run_loop() override {
        std::cout << "[Indexer] Started." << std::endl;
        MetricsManager::get().is_indexing = true;

        while (running) {
            // Scan data directory for new files
            // For MVP phase 5, we just sleep. Real impl watches ./data/pages
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        }

        MetricsManager::get().is_indexing = false;
        std::cout << "[Indexer] Stopped." << std::endl;
    }
};

}
