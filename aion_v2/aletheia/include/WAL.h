#ifndef ALETHEIA_WAL_H
#define ALETHEIA_WAL_H

#include <cstdint>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <fcntl.h>
#include <unistd.h>
#include <stdexcept>
#include <iostream>
#include <cstring>
#include "../../libaion/include/AionVector.h"

namespace aion {
namespace storage {

    // FIRST PRINCIPLES:
    // 1. ARIES Protocol: Log Sequence Number (LSN) orders all events.
    // 2. Physical-Logical Logging: Log "Insert Key X at Index Y" not just raw bytes (too big) or "Insert X" (too ambiguous during splits).
    // 3. Group Commit: Flush log buffer only when filled or timeout, amortizing fsync cost.

    using LSN = uint64_t;
    using TxnID = uint64_t;

    enum class LogType : uint8_t {
        BEGIN = 0x01,
        COMMIT = 0x02,
        ABORT = 0x03,
        INSERT = 0x10,
        DELETE = 0x11,
        UPDATE = 0x12,
        CHECKPOINT = 0x99
    };

    struct LogRecordHeader {
        uint32_t length; // Total record length
        LSN lsn;
        LSN prev_lsn; // Undo chain
        TxnID txn_id;
        LogType type;
        uint32_t checksum;
    };

    struct LogRecord {
        LogRecordHeader header;
        std::vector<uint8_t> payload;
    };

    class WAL {
    private:
        int fd_;
        std::atomic<LSN> current_lsn_;
        std::mutex mutex_;
        std::vector<uint8_t> buffer_;
        size_t buffer_offset_;

        static const size_t BUFFER_SIZE = 64 * 1024; // 64KB Group Commit Buffer

    public:
        WAL(const std::string& filename) : current_lsn_(0), buffer_offset_(0) {
            fd_ = open(filename.c_str(), O_RDWR | O_CREAT | O_APPEND, 0644);
            if (fd_ < 0) throw std::runtime_error("WAL Open Failed");

            buffer_.resize(BUFFER_SIZE);

            // Recover LSN from file size
            off_t size = lseek(fd_, 0, SEEK_END);
            current_lsn_ = size; // Simplification: LSN = Byte Offset
        }

        ~WAL() {
            flush();
            close(fd_);
        }

        LSN log_begin(TxnID txn_id) {
            return append(LogType::BEGIN, txn_id, {});
        }

        LSN log_commit(TxnID txn_id) {
            LSN lsn = append(LogType::COMMIT, txn_id, {});
            flush(); // Force persist on commit
            return lsn;
        }

        LSN log_insert(TxnID txn_id, uint32_t page_id, uint16_t slot, const std::vector<uint8_t>& data) {
            // Payload: [PageID][Slot][Data]
            std::vector<uint8_t> payload(sizeof(uint32_t) + sizeof(uint16_t) + data.size());
            uint8_t* ptr = payload.data();

            std::memcpy(ptr, &page_id, sizeof(uint32_t)); ptr += sizeof(uint32_t);
            std::memcpy(ptr, &slot, sizeof(uint16_t)); ptr += sizeof(uint16_t);
            std::memcpy(ptr, data.data(), data.size());

            return append(LogType::INSERT, txn_id, payload);
        }

        void flush() {
            std::unique_lock<std::mutex> lock(mutex_);
            if (buffer_offset_ == 0) return;

            ssize_t written = write(fd_, buffer_.data(), buffer_offset_);
            if (written != (ssize_t)buffer_offset_) {
                throw std::runtime_error("WAL Write Failed");
            }
            fsync(fd_); // Durability Barrier
            buffer_offset_ = 0;
        }

    private:
        LSN append(LogType type, TxnID txn_id, const std::vector<uint8_t>& payload) {
            std::unique_lock<std::mutex> lock(mutex_);

            uint32_t total_len = sizeof(LogRecordHeader) + payload.size();

            // Flush if full
            if (buffer_offset_ + total_len > BUFFER_SIZE) {
                // Must release lock to call flush? No, flush takes lock.
                // Refactor: flush_internal
                write(fd_, buffer_.data(), buffer_offset_);
                fsync(fd_);
                buffer_offset_ = 0;
            }

            LSN lsn = current_lsn_;

            LogRecordHeader h;
            h.length = total_len;
            h.lsn = lsn;
            h.prev_lsn = 0; // Look up txn table for prev_lsn in real impl
            h.txn_id = txn_id;
            h.type = type;
            h.checksum = 0; // Compute later

            // Serialize to buffer
            std::memcpy(buffer_.data() + buffer_offset_, &h, sizeof(LogRecordHeader));
            std::memcpy(buffer_.data() + buffer_offset_ + sizeof(LogRecordHeader), payload.data(), payload.size());

            // Update State
            buffer_offset_ += total_len;
            current_lsn_ += total_len;

            return lsn;
        }
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_WAL_H
