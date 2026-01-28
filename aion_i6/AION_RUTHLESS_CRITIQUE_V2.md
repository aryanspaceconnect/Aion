# AION i6 RUTHLESS CRITIQUE (V2)

**Auditor:** Principal Optimization Engineer
**Status:** FUNCTIONAL BUT SUB-OPTIMAL

---

## 1. Concurrency: False Sharing in `WorkStealingScheduler`
*   **The Flaw:** The `Worker` struct contains `deque`, `mutex`, and `thread`.
*   **The Reality:** These are packed contiguously in the `std::vector<unique_ptr<Worker>>`? No, unique_ptr allocates separately, so that's good.
*   **But:** The `deque` and `mutex` are adjacent in the struct. When Thread A locks its mutex, it invalidates the cache line for the deque. If Thread B tries to steal, it hits the same cache line.
*   **The Fix:** Align critical structures to cache lines (64 bytes). `alignas(64)` the Mutex.

## 2. Memory: `ArenaAllocator` Fragmentation
*   **The Flaw:** The Bump Pointer `offset` grows monotonically. `deallocate` does nothing.
*   **The Reality:** This is a "Region" allocator, not a general purpose one. It leaks memory until the process dies or the arena is reset.
*   **The Fix:** Accept this for "Batch Jobs" (Crawler), but for long-running services, we need a **Free List** for small blocks within the Arena.

## 3. Storage: `LSM_Tree` Sync I/O
*   **The Flaw:** `flush_unsafe` uses `std::ofstream` which blocks.
*   **The Reality:** The scheduler will stall when MemTable fills up.
*   **The Fix:** Offload flush to a background thread.

---

**Conclusion:** Aion i6 is robust, but lacks CPU cache awareness. We need Aion i7.
