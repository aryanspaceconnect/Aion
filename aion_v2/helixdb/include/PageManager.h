#ifndef HELIX_PAGE_MANAGER_H
#define HELIX_PAGE_MANAGER_H
#include <string>
#include "../../libaion/include/AionMemory.h"
namespace aion { namespace storage {
    const size_t PAGE_SIZE = 4096;
    using PageID = uint32_t;
    class PageManager {
    public:
        PageManager(std::string f, size_t s) {}
    };
}}
#endif
