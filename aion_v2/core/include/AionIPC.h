#ifndef AION_IPC_H
#define AION_IPC_H

#include <cstdint>
#include <atomic>

namespace aion {
namespace ipc {

    // Magic header to verify memory segment
    const uint32_t MAGIC = 0x41494F4E; // "AION"

    struct Header {
        uint32_t magic;
        uint32_t version;
        std::atomic<uint32_t> write_head;
        std::atomic<uint32_t> read_head;
        uint32_t buffer_size;
    };

    // Message Types
    enum class MsgType : uint8_t {
        DOC_INGEST = 0x01,
        QUERY_REQUEST = 0x02,
        QUERY_RESPONSE = 0x03
    };

    // The shared memory manager class
    class SharedMemory {
    public:
        virtual void attach(const char* name) = 0;
        virtual void detach() = 0;
        virtual bool write(const void* data, size_t size) = 0;
        virtual bool read(void* buffer, size_t size) = 0;
    };

}
}

#endif
