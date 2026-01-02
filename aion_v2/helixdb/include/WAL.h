#ifndef HELIX_WAL_H
#define HELIX_WAL_H
#include <vector>
#include <atomic>
namespace aion { namespace storage {
    using LSN = uint64_t;
    using TxnID = uint64_t;
    enum class LogType { BEGIN, COMMIT, INSERT };
    class WAL {
        std::atomic<LSN> lsn_{0};
    public:
        WAL(std::string f) {}
        LSN log_begin(TxnID t) { return lsn_++; }
        LSN log_commit(TxnID t) { return lsn_++; }
    };
}}
#endif
