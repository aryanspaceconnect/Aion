#include <iostream>
#include <vector>
#include "Protocol.hpp"

using namespace Alethea::IronWire;

void test_ironwire() {
    std::cout << "[IronWire] Testing Protocol..." << std::endl;

    // Create Packet
    Packet p;
    p.type = PacketType::PING;
    std::string msg = "Hello AION";
    p.payload.assign(msg.begin(), msg.end());

    // Serialize
    std::vector<uint8_t> data = p.serialize();
    std::cout << "[IronWire] Serialized " << data.size() << " bytes." << std::endl;

    // Deserialize
    try {
        Packet p2 = Packet::deserialize(data);
        std::string msg2(p2.payload.begin(), p2.payload.end());

        if (p2.type == PacketType::PING && msg2 == msg) {
             std::cout << "[IronWire] Integrity Check: PASS" << std::endl;
        } else {
             std::cout << "[IronWire] Integrity Check: FAIL" << std::endl;
        }
    } catch (const std::exception& e) {
        std::cout << "[IronWire] Error: " << e.what() << std::endl;
    }
}

int main() {
    test_ironwire();
    return 0;
}
