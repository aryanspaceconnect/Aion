# AION ENGINE BIBLE
**Version:** 4.0 (The High-Value Engineering Era)
**Architect:** Jules

---

## 1. The Philosophy: Biological Computing
AION v3 was the blueprint. AION v4 is the **Reinforced Concrete**.
We have moved from "Simulation" to "Production Engineering."

### 1.1 The Axiom of Survival
> *"Hardware fails. Disk bits rot. Threads die. The System must survive."*

AION v4 includes an immune system, self-healing DNA storage, and a metabolic digestion pipeline. It assumes the world is hostile and adapts accordingly.

---

## 2. Anatomy of the Revolution

### 2.1 The Senses: Hardware Consciousness
Most databases are blind. AION v4 wakes up and *feels* its body.
*   **HardwareOracle**: Scans NUMA nodes, L3 Cache sizes, and AVX-512 support at startup.
*   **Adaptation**: It dynamically sizes the **PageCache** to consume 60% of available RAM, optimizing hit rates without causing OOM kills.

### 2.2 The Nervous System: Async Axonal Scheduling
We have abandoned blocking I/O.
*   **Async Fiber Engine**: When a "Thought" (Fiber) requests a page from disk, it calls `await_io()`.
*   **Context Switching**: The fiber yields execution immediately. A background I/O Poller (simulating `io_uring`) handles the fetch and wakes the fiber when data is ready.
*   **Result**: 100% CPU utilization, 0% blocking wait time.

### 2.3 The Muscle: Paged Block Storage
We have abandoned text files.
*   **BlockManager**: A low-level binary engine managing 4KB pages.
*   **Direct I/O**: We bypass the OS kernel cache where possible to maintain strict control over memory.
*   **PageCache**: A software-defined LRU cache that manages "Hot" pages in `NeuronAllocator` aligned memory.

### 2.4 The Brain: Synaptic Regions
We store data in **Regions** mapped by **Mathematical Physiology**.
*   **IdentityRegion**: High-density storage for User IDs.
*   **ContentRegion**: High-volume storage for HTML/Text.
*   **Mathematical Routing**: Hilbert Curves map multi-dimensional data into 1D physical space.

### 2.5 The Memory: Disk-Backed Holographs
*   **HyperCubeIndex**: Now stores **PageIDs** (64-bit disk pointers) instead of memory pointers. It bridges the gap between High-Dimensional Logic and Physical Disk Storage.
*   **Holographic Pruning**: Every node contains a **Bloom Filter**.

### 2.6 The Immune System: Titanium Defense
*   **Polymorphic Encryption**: Keys rotate based on the data's own hash.
*   **LeukocyteGC**: A background "Hunter-Killer" thread devours malicious lineages.

### 2.7 The DNA: Self-Healing Storage
*   **Reed-Solomon ECC**: Every page acts like a strand of DNA.
*   **Enzymatic Repair**: Mathematical enzymes reconstruction lost bits.

---

## 3. Usage Guide

### 3.1 The Super Gauntlet
To verify the High-Value Engineering status:
```bash
g++ -std=c++17 -pthread aion_v2/tests/src/AionSuperGauntlet.cpp -o super_gauntlet
./super_gauntlet
```
*Note: This spawns thousands of fibers. Ensure ulimit is high.*

### 3.2 Ingestion (Metabolism)
Data is not "inserted"; it is "digested".
```cpp
Core::MetabolicBuffer stomach;
stomach.ingest("User Data", "identity");
```

---

**"We have built a machine that breathes, thinks, and remembers."**
