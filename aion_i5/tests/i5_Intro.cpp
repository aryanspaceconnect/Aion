#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <vector>

// Core Systems
#include "../src/core/memory/QuantumAllocator.hpp"
#include "../src/core/types/AionString.hpp"
#include "../src/core/scheduler/FluxScheduler.hpp"
#include "../src/core/storage/ChronoGraph.hpp"
#include "../src/core/security/FluxImmune.hpp"

using namespace Aion::I5;

// Helper for narrative delays
void narrate(const std::string& msg) {
    std::cout << "\n[NARRATOR] " << msg << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
}

void system_log(const std::string& sys, const std::string& msg) {
    std::cout << "  [" << sys << "] " << msg << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

int main() {
    narrate("Welcome to Aion i5. Booting the Digital Organism...");

    // 1. Memory (The Stomach)
    narrate("Chapter 1: The Birth of Thought (Memory)");
    Memory::QuantumAllocator stomach;
    system_log("QuantumAllocator", "Initialized with 1GB Capacity.");

    void* brain_cell = stomach.allocate(64);
    system_log("QuantumAllocator", "Allocated 64 bytes for a new Thought.");

    // 2. Types (The Language)
    narrate("Chapter 2: Giving it a Name (String Integrity)");
    Types::String name("Hello, World!");
    system_log("AionString", "Thought labeled: '" + std::string(name.c_str()) + "'");
    system_log("AionString", "Length verified: " + std::to_string(name.length()));

    // 3. Concurrency (The Nervous System)
    narrate("Chapter 3: The Reflex Arc (Scheduler)");
    Scheduler::FluxScheduler nerves;

    nerves.spawn([&](){
        system_log("FluxScheduler", "Fiber 1: I am awake.");
        system_log("FluxScheduler", "Fiber 1: I need to recall a memory from disk...");

        nerves.async_io([](){
            system_log("IO_Muscle", "Fetching data from deep storage (simulated 100ms)...");
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        });

        system_log("FluxScheduler", "Fiber 1: I am back! No blocking occurred.");
    });

    // Run the scheduler briefly
    std::thread pulse([&](){
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        nerves.shutdown();
    });
    nerves.run();
    pulse.join();

    // 4. Storage (Time Travel)
    narrate("Chapter 4: The Time Machine (ChronoGraph)");
    Storage::ChronoStorage memory;
    std::vector<uint8_t> thought_v1 = {'I', 'd', 'e', 'a', '1'};
    std::vector<uint8_t> thought_v2 = {'I', 'd', 'e', 'a', '2'};

    memory.write(1, thought_v1);
    uint64_t past = memory.now();
    system_log("ChronoGraph", "Saved Version 1 at T=" + std::to_string(past));

    std::this_thread::sleep_for(std::chrono::seconds(1));

    memory.write(1, thought_v2);
    uint64_t present = memory.now();
    system_log("ChronoGraph", "Saved Version 2 at T=" + std::to_string(present));

    narrate("Time Traveling back to T=" + std::to_string(past) + "...");
    auto memory_from_past = memory.read(1, past);
    std::string s_past(memory_from_past.begin(), memory_from_past.end());
    system_log("ChronoGraph", "Retrieved: " + s_past);

    if (s_past == "Idea1") narrate("Time Travel Successful.");

    // 5. Immunity (The Defense)
    narrate("Chapter 5: The Infection (Immune System)");
    Security::FluxImmuneSystem white_cells;

    white_cells.add_link("BadIdea", "WorseIdea");
    white_cells.add_link("WorseIdea", "TerribleIdea");
    system_log("FluxImmune", "Detected Viral Lineage: BadIdea -> WorseIdea -> TerribleIdea");

    white_cells.devour("BadIdea");
    if (!white_cells.exists("TerribleIdea")) {
        system_log("FluxImmune", "Infection Eradicated recursively.");
    }

    // 6. Cleanup
    narrate("Chapter 6: Recycling (Death)");
    stomach.deallocate(brain_cell, 64);
    system_log("QuantumAllocator", "Memory returned to the slab.");

    narrate("Simulation Complete. The Organism sleeps.");
    return 0;
}
