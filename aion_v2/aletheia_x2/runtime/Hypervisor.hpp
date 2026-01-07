#pragma once

#include <iostream>
#include <vector>
#include <memory>
#include <thread>
#include <chrono>

#include "../core/ZigguratNode.hpp"
#include "../fabric/GPUDirectEngine.hpp"
#include "../security/MerkleBetaDiff.hpp"

namespace AletheiaX2::Runtime {

    enum class RingLevel {
        KERNEL_MINUS_1,
        SUPERVISOR_0,
        USER_SPACE_3
    };

    /**
     * @brief The BIOS-Level Hypervisor.
     * Manages the lifecycle of the Aletheia-X2 Uni-Kernel Application.
     */
    class Hypervisor {
        std::unique_ptr<Fabric::GPUDirectEngine> fabric;
        std::unique_ptr<Core::Ziggurat<128>> storage; // 128-dim vectors
        std::unique_ptr<Security::MerkleBetaEngine> security;

        bool running = false;

    public:
        static Hypervisor& get_instance() {
            static Hypervisor instance;
            return instance;
        }

        void boot() {
            std::cout << "[HYPERVISOR] Boot sequence initiated..." << std::endl;

            // Ring -1: Hardware / Kernel Bypass
            init_ring_minus_1();

            // Ring 0: Allocators & Core Services
            init_ring_0();

            // User Space: Application Load
            init_user_space();

            running = true;
            std::cout << "[HYPERVISOR] System Active. The Phase-Lattice is Online." << std::endl;
        }

        void shutdown() {
             std::cout << "[HYPERVISOR] Shutdown sequence..." << std::endl;
             running = false;
        }

    private:
        Hypervisor() = default;

        void init_ring_minus_1() {
            std::cout << "[RING -1] Initializing GPUDirect Fabric..." << std::endl;
            // Setup DPDK/SPDK rings would happen here
            fabric = std::make_unique<Fabric::GPUDirectEngine>();
        }

        void init_ring_0() {
            std::cout << "[RING 0] Initializing Ziggurat Allocators & Merkle-Beta Security..." << std::endl;
            storage = std::make_unique<Core::Ziggurat<128>>();
            security = std::make_unique<Security::MerkleBetaEngine>();
        }

        void init_user_space() {
            std::cout << "[USER] Loading Application Logic..." << std::endl;
            // Load plugins, Wasm runtimes, etc.
        }
    };
}
