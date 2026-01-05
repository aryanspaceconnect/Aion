#include <vector>
#include <iostream>
#include <map>
#include <cstdint>

namespace Aion {
namespace Wasm {

enum Opcode {
    LOAD = 0x01,
    STORE = 0x02,
    ADD = 0x03,
    HALT = 0xFF
};

// The Sandbox
class WasmRuntime {
private:
    std::vector<uint8_t> linear_memory;
    const size_t HEAP_SIZE = 4096;

public:
    WasmRuntime() {
        linear_memory.resize(HEAP_SIZE);
    }

    // Execute Bytecode
    bool run(const std::vector<uint8_t>& code) {
        size_t ip = 0; // Instruction Pointer
        uint8_t reg_a = 0;

        while (ip < code.size()) {
            uint8_t op = code[ip++];

            switch (op) {
                case LOAD: {
                    if (ip >= code.size()) return false;
                    uint8_t addr = code[ip++];
                    // BOUNDS CHECK (The Muscle)
                    if (addr >= HEAP_SIZE) {
                        std::cerr << "[WASM] TRAP: Out of Bounds Read at " << (int)addr << std::endl;
                        return false;
                    }
                    reg_a = linear_memory[addr];
                    break;
                }
                case STORE: {
                    if (ip >= code.size()) return false;
                    uint8_t addr = code[ip++];
                    if (addr >= HEAP_SIZE) {
                        std::cerr << "[WASM] TRAP: Out of Bounds Write at " << (int)addr << std::endl;
                        return false;
                    }
                    linear_memory[addr] = reg_a;
                    break;
                }
                case HALT:
                    return true;
                default:
                    std::cerr << "[WASM] TRAP: Illegal Instruction " << (int)op << std::endl;
                    return false;
            }
        }
        return true;
    }
};

} // namespace Wasm
} // namespace Aion
