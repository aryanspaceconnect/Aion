#include <iostream>
#include <thread>
#include "../include/AionArena.h"
#include "../../net/include/Epoll.h"
#include "../../aletheia/include/PageManager.h"
#include "../../aletheia/include/BPlusTree.h"

using namespace aion;

int main() {
    std::cout << "[AION CORE] Initializing..." << std::endl;

    // 1. Storage
    storage::PageManager pm("aion.db", 10000);
    storage::BPlusTree index(pm, "main_index");

    // 2. Net
    net::EpollServer server(8080);

    // 3. Loop
    // server.on_connect([](int fd){ ... });
    std::thread net_thread([&](){
        server.run();
    });

    net_thread.join();
    return 0;
}
