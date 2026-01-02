#ifndef HELIX_TRANSACTION_H
#define HELIX_TRANSACTION_H
#include "WAL.h"
namespace aion { namespace storage {
    class Transaction {
    public:
        TxnID id;
    };
    class TransactionManager {
        WAL& wal_;
    public:
        TransactionManager(WAL& w) : wal_(w) {}
        Transaction* begin() { return new Transaction(); }
        void commit(Transaction* t) { delete t; }
    };
}}
#endif
