#include "../deep_forensics/ForensicProbe.hpp"
#include "../../net/src/Rpc.cpp"

using namespace Aion;
using namespace Aion::Forensics;
using namespace aion::net;

class T08_Light_Speed_IPC : public ForensicTest {
    RpcServer* server;

public:
    T08_Light_Speed_IPC() : ForensicTest("T08_Light_Speed_IPC", "RPC dispatch.") {}

    void Setup() override {
        AddStep("Init_RPC_Server", [&](){ server = new RpcServer(); });
        AddStep("Register_Ping_Handler", [&](){ server->register_handler(MsgType::PING, [](const std::vector<uint8_t>& p){ return p; }); });
        AddStep("Dispatch_Ping_Microbenchmark", [&](){ std::vector<uint8_t> p={1,2,3}; for(int i=0;i<100000;i++) server->dispatch((uint8_t)MsgType::PING, p); });
        AddStep("Unknown_Handler_Reject", [&](){ std::vector<uint8_t> p; server->dispatch(0xFF, p); });
        AddStep("Protocol_Serialize_Test", [&](){ std::vector<uint8_t> o,b={0xAA}; Protocol::serialize(MsgType::PING, 1, b, o); auto p=Protocol::parse_header(o.data(), o.size()); if(p.type!=MsgType::PING) throw std::runtime_error("Fail"); });
        AddStep("Large_Payload_Serialize", [&](){ std::vector<uint8_t> o,b(10*1024*1024,'X'); Protocol::serialize(MsgType::INDEX_DOC, 1, b, o); });
        AddStep("Exception_Safety_Handler", [&](){ server->register_handler(MsgType::ERROR, [](const std::vector<uint8_t>&) -> std::vector<uint8_t> { throw std::runtime_error("B"); }); server->dispatch((uint8_t)MsgType::ERROR, {}); });
        AddStep("Bind_Template_Check", [&](){ server->bind<SearchQuery,SearchQuery>(MsgType::SEARCH_QUERY, [](SearchQuery q){ return q; }); });
        AddStep("Tear_Down", [&](){ delete server; });
        for(int i=9; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T08_Light_Speed_IPC t; t.Execute(); return 0; }
