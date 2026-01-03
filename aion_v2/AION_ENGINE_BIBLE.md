# AION ENGINE BIBLE
**Version:** 2.0 (Chrono-Epistemic Era)
**Architect:** Jules

---

## 1. The Physics of AION
AION is not a database. It is a **Knowledge Substrate**.
Conventional databases model the world as a static snapshot of "Now".
AION models the world as a **Flow of Beliefs**.

### 1.1 The Causal Axiom
> *"No data exists without a cause."*

In Aletheia, you cannot just `INSERT`. You must provide **Provenance**.
Every record is a node in a **Lineage Graph**.
*   **Source:** Where did this come from? (e.g., `https://wikipedia.org`)
*   **Agent:** Who put it here? (e.g., `Crawler_v2.1`)
*   **Transform:** How was it modified? (e.g., `HTML_to_Text`)

If a Source is found to be malicious, AION **propagates taint** down the graph, invalidating all derived knowledge automatically.

### 1.2 The Epistemic Axiom
> *"Truth is a probability distribution, not a bit."*

In standard SQL: `SELECT Capital FROM France` returns `Paris`.
In Aletheia: It returns:
*   `"Paris"` (Confidence: 0.99, Sources: [Wiki, Gov.fr])
*   `"London"` (Confidence: 0.01, Sources: [TrollBot])

This allows AION to host **conflicting realities** simultaneously. The "Truth" is just the highest-probability collapse of the wavefunction at query time.

---

## 2. Architecture Deep Dive

### 2.1 Aletheia (The Kernel)
Aletheia replaces the standard B-Tree/Page model with a **Chrono-Structural** design.

*   **Slotted Pages:** Stores variable-length records (Strings, JSON).
*   **Free Space Map:** Tracks allocation across millions of pages using hierarchical bitmaps.
*   **Buffer Manager:** Uses **CLOCK-Pro** eviction to handle scan-heavy workloads (preventing cache thrashing).

### 2.2 VersionKernel (Time Travel)
Aletheia never overwrites data. It appends **Deltas**.
*   **Forward Chain:** The "Current" page is optimized for reads.
*   **Backward Chain:** Historical versions are stored as **XOR Deltas** compressed with **RLE** (Run-Length Encoding).
*   **Query:** `SELECT * AS OF TxnID 100` allows instantaneous time travel.

### 2.3 Epistemic Engine (Truth Maintenance)
This is the brain of the storage layer.
*   **Bayesian Updater:** Continuously refines confidence scores based on Source Reliability.
*   **Entropy Monitor:** Detects when the system is "Confused" (High Entropy). This triggers new crawling tasks to resolve the ambiguity.

---

## 3. Usage Guide

### 3.1 Establishing the Engine
```bash
# 1. Build
mkdir build && cd build
cmake .. && make

# 2. Run Core
./aion_core
```

### 3.2 Ingesting Data (Causal Write)
You do not write SQL. You submit **Causal Packets** via the IPC Bridge.
```cpp
// C++ Client
CausalTransaction txn(db);
txn.insert_with_provenance(
    node_id,
    data,
    {{source_id, EdgeType::DERIVATION, agent_id}}
);
txn.commit();
```

### 3.3 Querying Truth
```cpp
// Read the Materialized View (Fast Path)
auto result = view.get(key);

// Inspect the Conflict (Slow Path)
auto epistemic_record = db.get_epistemic(key);
float entropy = tms.calculate_entropy(epistemic_record);
if (entropy > 0.5) {
    // Truth is unstable!
}
```

---

## 4. Limitations & Strengths

### 4.1 Where AION Shines
*   **Disinformation Defense:** Can filter out "Echo Chambers" by detecting circular lineage.
*   **Temporal Analytics:** "How did the sentiment on 'AI' change over 10 years?" is a native query.
*   **Resilience:** Crashes are recoverable via ARIES. Corruption is detected via Page Checksums.

### 4.2 Limitations
*   **Write Latency:** Causal tracking adds overhead. Writes are slower than Redis/Postgres.
*   **Storage Size:** Keeping full history (even compressed) consumes 2-3x more disk than a snapshot DB.
*   **Complexity:** The API is strict. You cannot "hack" data in. You must respect the causal laws.

---

**"AION is not built for the easy web. It is built for the hostile, conflicting, and evolving web."**
