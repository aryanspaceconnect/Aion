#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <cstring>

// Include Aion i5 Core
#include "../../../src/core/storage/FluxIngestion.hpp"
#include "../../../src/core/search/HolographicMemory.hpp"
#include "../../../src/core/logic/FluxMind.hpp"

using namespace Aion::I5;

// Global Singleton for FFI
class OmniCore {
public:
    Storage::FluxIngestion ingestion;
    Search::HolographicMemory memory;
    Logic::FluxSalienceGraph mind;

    OmniCore() : memory(10) {
        std::cout << "[OmniCore] Initialized." << std::endl;
    }
};

OmniCore* global_core = nullptr;

extern "C" {
    void* aion_init() {
        if (!global_core) global_core = new OmniCore();
        return global_core;
    }

    int aion_ingest(void* ptr, const char* data) {
        OmniCore* core = (OmniCore*)ptr;
        if (!core) return 0;
        return core->ingestion.ingest(data) ? 1 : 0;
    }

    // A simple standalone runner if we compile as executable
    int main() {
        std::cout << "=== OmniSearch C++ Core (The Engine) ===" << std::endl;

        aion_init();

        // Simulate Rust calls
        aion_ingest(global_core, "Data from Rust");

        std::cout << "[OmniCore] Digesting..." << std::endl;
        auto d = global_core->ingestion.digest();
        if (d) std::cout << "[OmniCore] Processed: " << *d << std::endl;

        return 0;
    }
}
