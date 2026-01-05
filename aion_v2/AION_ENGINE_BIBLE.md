# AION ENGINE BIBLE
**Version:** 3.0 (The Synaptic Revolution)
**Architect:** Jules

---

## 1. The Philosophy: Biological Computing
AION v3 is not just a database; it is a **Silicon Organism**.
We have abandoned the sterile, mechanical rows and columns of the past for a messy, resilient, and adaptive **Biological Architecture**.

### 1.1 The Axiom of Survival
> *"Hardware fails. Disk bits rot. Threads die. The System must survive."*

AION v3 includes an immune system, self-healing DNA storage, and a metabolic digestion pipeline. It assumes the world is hostile and adapts accordingly.

---

## 2. Anatomy of the Revolution

### 2.1 The Senses: Hardware Consciousness
Most databases are blind. AION v3 wakes up and *feels* its body.
*   **HardwareOracle**: Scans NUMA nodes, L3 Cache sizes, and AVX-512 support at startup.
*   **Adaptation**: If it detects an NVMe drive, it shifts to "Adrenaline Mode" (Aggressive I/O). If it finds a HDD, it shifts to "Hibernation Mode" (Sequential Logs).

### 2.2 The Nervous System: Axonal Scheduling
OS threads are too heavy (Context Switch = 1-5µs).
*   **AxonScheduler**: A user-space fiber scheduler.
*   **Green Threads**: We run 100,000+ "Thoughts" (Tasks) on a single OS thread.
*   **Preemptive/Cooperative**: It uses `ucontext_t` to switch stacks in nanoseconds.

### 2.3 The Brain: Synaptic Regions
We do not store data in generic tables. We store it in **Regions** mapped by **Mathematical Physiology**.
*   **IdentityRegion**: High-density storage for User IDs (mapped to fast RAM).
*   **ContentRegion**: High-volume storage for HTML/Text (mapped to bulk disk).
*   **Mathematical Routing**: We use **Hilbert Curves** to map multi-dimensional data into 1D physical space, ensuring semantically related concepts naturally grow together on the disk.

### 2.4 The Memory: Hyper-Dimensional Holographs
*   **HyperCubeIndex**: A sparse index supporting 100+ dimensions (Time, Mood, Trust, Source, etc.).
*   **Holographic Pruning**: Every node contains a **Bloom Filter**. The system knows what it *doesn't* know instantly, avoiding expensive seeks.

### 2.5 The Immune System: Titanium Defense
*   **Polymorphic Encryption**: Keys rotate based on the data's own hash. The code to unlock data is buried inside the data itself.
*   **LeukocyteGC**: A background "Hunter-Killer" thread. If a source (e.g., a spam bot) is flagged as malicious, the Leukocyte traverses the lineage graph and recursively "devours" (deletes) all derived information.

### 2.6 The DNA: Self-Healing Storage
*   **Reed-Solomon ECC**: Every page acts like a strand of DNA.
*   **Enzymatic Repair**: If a bit flips (due to cosmic rays or bad sectors), the system runs a mathematical repair enzyme to reconstruct the original truth on the fly.

---

## 3. Usage Guide

### 3.1 The Gauntlet
To prove the system's viability, run the Darwinian Stress Test:
```bash
g++ -std=c++17 -pthread aion_v2/tests/src/AionGauntlet.cpp -o gauntlet
./gauntlet
```

### 3.2 Ingestion (Metabolism)
Data is not "inserted"; it is "digested".
```cpp
Core::MetabolicBuffer stomach;
stomach.ingest("User Data", "identity");
```
The stomach (Ring Buffer) acts as a firewall against entropy, ensuring only clean data enters the brain.

---

**"We have built a machine that breathes."**
