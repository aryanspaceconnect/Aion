#ifndef ALETHEIA_TRANSACTION_H
#define ALETHEIA_TRANSACTION_H

#include <cstdint>
#include <vector>
#include <atomic>
#include <unordered_map>
#include <mutex>
#include <iostream>
#include <stdexcept>
#include "WAL.h"

namespace aion {
namespace storage {

    using TxnID = uint64_t;
    const TxnID MAX_TXN_ID = 0xFFFFFFFFFFFFFFFF;

    struct WriteRecord {
        uint32_t page_id;
        uint16_t slot_id;
    };

    enum class TxnState {
        ACTIVE,
        COMMITTING,
        COMMITTED,
        ABORTED
    };

    class Transaction {
    private:
        TxnID id_;
        TxnState state_;
        TxnID read_ts_;
        std::vector<WriteRecord> write_set_;

    public:
        Transaction(TxnID id, TxnID read_ts)
            : id_(id), state_(TxnState::ACTIVE), read_ts_(read_ts) {}

        TxnID id() const { return id_; }
        TxnState state() const { return state_; }
        TxnID read_ts() const { return read_ts_; }

        void add_write(uint32_t page_id, uint16_t slot_id) {
            write_set_.push_back({page_id, slot_id});
        }

        const std::vector<WriteRecord>& write_set() const {
            return write_set_;
        }

        void set_state(TxnState s) { state_ = s; }
    };

    class TransactionManager {
    private:
        std::atomic<TxnID> next_txn_id_;
        std::mutex mutex_;
        std::unordered_map<TxnID, Transaction*> active_txns_;
        WAL& wal_;

    public:
        TransactionManager(WAL& wal) : next_txn_id_(1), wal_(wal) {}

        Transaction* begin() {
            std::unique_lock<std::mutex> lock(mutex_);
            TxnID id = next_txn_id_++;
            TxnID read_ts = id;

            Transaction* txn = new Transaction(id, read_ts);
            active_txns_[id] = txn;

            wal_.log_begin(id);
            return txn;
        }

        void commit(Transaction* txn) {
            std::unique_lock<std::mutex> lock(mutex_);
            if (txn->state() != TxnState::ACTIVE) throw std::runtime_error("Invalid Txn State");

            txn->set_state(TxnState::COMMITTING);

            wal_.log_commit(txn->id());

            txn->set_state(TxnState::COMMITTED);
            active_txns_.erase(txn->id());
            delete txn;
        }

        void abort(Transaction* txn) {
            std::unique_lock<std::mutex> lock(mutex_);
            txn->set_state(TxnState::ABORTED);
            active_txns_.erase(txn->id());
            delete txn;
        }

        bool is_visible(TxnID txn_id, TxnID record_created_by, TxnID record_deleted_by) {
            if (record_created_by > txn_id) return false;
            if (record_deleted_by != 0 && record_deleted_by <= txn_id) return false;
            return true;
        }
    };

}
}

#endif // ALETHEIA_TRANSACTION_H
