#include <functional>
#include <unordered_map>
#include <vector>
#include <iostream>
#include "../../include/Protocol.h"

namespace aion {
namespace net {

    // FIRST PRINCIPLES:
    // 1. Function Pointers: Fast dispatch.
    // 2. Type Erasure: void* or std::vector<u8> for payload.
    // 3. Serialization Traits: Auto-convert vector<u8> -> MyStruct.

    using RpcHandler = std::function<std::vector<uint8_t>(const std::vector<uint8_t>&)>;

    class RpcServer {
    private:
        std::unordered_map<uint8_t, RpcHandler> handlers_;

    public:
        void register_handler(MsgType type, RpcHandler handler) {
            handlers_[static_cast<uint8_t>(type)] = handler;
        }

        std::vector<uint8_t> dispatch(uint8_t type, const std::vector<uint8_t>& payload) {
            if (handlers_.find(type) != handlers_.end()) {
                try {
                    return handlers_[type](payload);
                } catch (const std::exception& e) {
                    std::cerr << "RPC Error: " << e.what() << std::endl;
                    return {}; // Error packet
                }
            }
            return {}; // Unknown method
        }

        // Helper to bind C++ functions
        template <typename Req, typename Res>
        void bind(MsgType type, std::function<Res(Req)> func) {
            register_handler(type, [func](const std::vector<uint8_t>& raw_req) -> std::vector<uint8_t> {
                // Deserialize Req
                Req req; // Req::deserialize(raw_req);

                // Call
                Res res = func(req);

                // Serialize Res
                // return Res::serialize(res);
                return {};
            });
        }
    };

} // namespace net
} // namespace aion
