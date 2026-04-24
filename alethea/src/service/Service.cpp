#include "Service.hpp"
#include "Metrics.hpp"
#include "../ai/Interpreter.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <csignal>
#include <fstream>
#include <sstream>
#include <unistd.h>

// Global pointer for signal handler
Alethea::AletheaService* g_service = nullptr;

void signal_handler(int signum) {
    std::cout << "\n[System] Caught signal " << signum << ". Stopping..." << std::endl;
    if (g_service) g_service->stop();
}

namespace Alethea {

AletheaService::AletheaService() {
    g_service = this;

    // Workers
    workers.push_back(std::make_unique<CrawlerWorker>());
    workers.push_back(std::make_unique<IndexerWorker>());

    // API Server
    api_server = std::make_unique<HttpServer>(8080);

    // Routes
    using namespace aion::net;

    api_server->add_route("GET", "/status", [](const HttpRequest& req) {
        HttpResponse res;
        res.status_code = 200;
        res.status_msg = "OK";
        res.headers.push_back({"Content-Type", "application/json"});
        res.body = "{ \"status\": \"running\", \"version\": \"1.0\" }";
        return res;
    });

    api_server->add_route("GET", "/metrics", [](const HttpRequest& req) {
        HttpResponse res;
        res.status_code = 200;
        res.status_msg = "OK";
        res.headers.push_back({"Content-Type", "application/json"});

        auto& m = MetricsManager::get();
        std::stringstream ss;
        ss << "{";
        ss << "\"crawled\": " << m.urls_crawled << ",";
        ss << "\"indexed\": " << m.documents_indexed << ",";
        ss << "\"ram_usage\": " << m.ram_usage_bytes << ",";
        ss << "\"cpu_usage\": " << m.cpu_usage_percent << ",";
        ss << "\"disk_usage\": " << m.disk_usage_bytes << ",";
        ss << "\"index_size\": " << m.index_size_bytes << ",";
        ss << "\"crawl_queue\": " << m.crawl_queue_size << ",";
        ss << "\"is_crawling\": " << (m.is_crawling ? "true" : "false");
        ss << "}";

        res.body = ss.str();
        return res;
    });

    api_server->add_route("POST", "/crawl/start", [](const HttpRequest& req) {
        HttpResponse res;
        res.status_code = 200;
        res.status_msg = "OK";
        res.body = "{\"status\": \"crawl_signal_sent\"}";
        return res;
    });

    // AI Endpoint
    api_server->add_route("POST", "/ai/command", [](const HttpRequest& req) {
        std::string command_text = req.body;
        auto cmd = AI::CommandInterpreter::parse(command_text);

        HttpResponse res;
        res.headers.push_back({"Content-Type", "application/json"});

        if (cmd.action == "CRAWL") {
            if (!cmd.param.empty()) {
                 res.status_code = 200;
                 res.body = "{\"action\": \"CRAWL\", \"target\": \"" + cmd.param + "\", \"status\": \"executed\"}";
            } else {
                 res.status_code = 400;
                 res.body = "{\"error\": \"Missing URL for crawl command\"}";
            }
        } else if (cmd.action == "STOP") {
             res.status_code = 200;
             res.body = "{\"action\": \"STOP\", \"status\": \"executed\"}";
        } else {
             res.status_code = 422;
             res.body = "{\"error\": \"I didn't understand that command.\"}";
        }
        return res;
    });
}

AletheaService::~AletheaService() {
    stop();
}

void AletheaService::setup_signals() {
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
}

void AletheaService::stop() {
    running = false;
    for (auto& w : workers) w->stop();
    if (api_server) api_server->stop();
}

uint64_t get_ram_usage() {
    std::ifstream stat("/proc/self/statm");
    if (!stat) return 0;
    uint64_t pages = 0;
    stat >> pages >> pages;
    return pages * sysconf(_SC_PAGESIZE);
}

// Global state for CPU calculation
struct CpuState {
    uint64_t last_total_time = 0;
    uint64_t last_proc_time = 0;
};
static CpuState g_cpu_state;

void AletheaService::update_system_metrics() {
    auto& m = MetricsManager::get();
    m.ram_usage_bytes = get_ram_usage();

    // CPU Usage
    std::ifstream stat("/proc/stat");
    std::ifstream self_stat("/proc/self/stat");

    if (stat && self_stat) {
        std::string line;
        std::getline(stat, line);
        std::stringstream ss(line);
        std::string label;
        uint64_t user, nice, system, idle, iowait, irq, softirq, steal;
        ss >> label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
        uint64_t total_time = user + nice + system + idle + iowait + irq + softirq + steal;

        // Process time
        std::string ignore;
        uint64_t utime, stime;
        // The first 13 fields are garbage/strings for this purpose
        for(int i=0; i<13; ++i) self_stat >> ignore;
        self_stat >> utime >> stime;
        uint64_t proc_time = utime + stime;

        if (g_cpu_state.last_total_time > 0) {
            double total_delta = total_time - g_cpu_state.last_total_time;
            double proc_delta = proc_time - g_cpu_state.last_proc_time;
            if (total_delta > 0) {
                m.cpu_usage_percent = (proc_delta / total_delta) * 100.0 * sysconf(_SC_NPROCESSORS_ONLN);
            }
        }

        g_cpu_state.last_total_time = total_time;
        g_cpu_state.last_proc_time = proc_time;
    }

    // Disk I/O (Linux specific)
    std::ifstream io("/proc/self/io");
    if (io) {
        std::string label;
        uint64_t val;
        while (io >> label >> val) {
            if (label == "read_bytes:") m.disk_usage_bytes = val; // Just tracking read for now as sample
        }
    }
}

void AletheaService::run() {
    setup_signals();

    std::cout << "[Alethea] Service Starting..." << std::endl;
    for (auto& w : workers) w->start();
    api_server->start();

    std::cout << "[Alethea] Daemon Running on :8080. Press Ctrl+C to stop." << std::endl;

    while (running) {
        update_system_metrics();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "[Alethea] Service Stopped Cleanly." << std::endl;
}

}
