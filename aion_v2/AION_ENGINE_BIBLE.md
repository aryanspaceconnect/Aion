# AION ENGINE BIBLE
**Version:** 4.1 (The Fortified Citadel)
**Architect:** Jules

---

## 1. The Philosophy: Biological Computing & Security
AION v4.1 is not just an organism; it is an **Immune Organism**.
We have moved from "Production Engineering" to "Military-Grade Robustness."

### 1.1 The Axiom of Survival
> *"Trust nothing. Verify everything. Encrypt always."*

---

## 2. Anatomy of the Revolution

### 2.1 The Senses: Hardware Consciousness
*   **HardwareOracle**: Scans NUMA nodes, L3 Cache sizes, and AVX-512 support.
*   **Adaptation**: Dynamic sizing of **PageCache** (60% RAM).

### 2.2 The Nervous System: Async Axonal Scheduling
*   **Async Fiber Engine**: Non-blocking I/O (`await_io`).
*   **Watchdog Cortex**: A background thread monitors fiber execution. If a "Thought" runs >200ms (DoS attempt), it is flagged and neutralized.

### 2.3 The Muscle: Paged Block Storage
*   **BlockManager**: Low-level binary engine.
*   **Encryption at Rest**: All pages are XOR-Encrypted using the PageID as a nonce before hitting the disk.
*   **Write-Ahead Log (WAL)**: Every transaction is journaled to `universe.wal` before execution, guaranteeing crash consistency.

### 2.4 The Brain: Synaptic Regions & Gatekeepers
*   **RegionManager**: Semantic routing (Identity, Content, Graph).
*   **Access Control (ACL)**: The `PageCache` now enforces strict permissions. `Region 0` (Identity) is accessible ONLY by Admins.
*   **NeuronAllocator**: Includes a **Free List** to recycle memory, preventing leaks.

### 2.5 The Memory: Secured Holographs
*   **HyperCubeIndex**:
    *   **Input Sanitization**: Keys > 256 bytes are rejected (Buffer Overflow Defense).
    *   **Integrity Checksums**: Every node has a CRC32 checksum to detect in-memory corruption (Cosmic Rays / Rowhammer).

### 2.6 The Immune System: Titanium Defense
*   **Replay Protection**: `MetabolicBuffer` tracks nonces to prevent duplicate ingestion.
*   **Race Defense**: Lock-Free CAS (Compare-And-Swap) logic ensures thread safety.
*   **LeukocyteGC**: Background "Hunter-Killer" thread.

---

## 3. Usage Guide

### 3.1 The Security Suite
To verify the hardened defenses:
```bash
g++ -std=c++17 -pthread aion_v2/tests/src/AionSecurityTest.cpp -o security_test
./security_test
```

### 3.2 Ingestion (Metabolism)
```cpp
Core::MetabolicBuffer stomach;
stomach.ingest("User Data", "identity", nonce); // Nonce required!
```

---

**"We have built a machine that breathes, thinks, remembers, and defends itself."**
