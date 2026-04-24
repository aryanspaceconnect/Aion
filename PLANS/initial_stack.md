# Initial Stack & Implementation Plan

## Core Architecture
AION v3 will use a hybrid architecture to balance development velocity (Python) with high performance (Rust/C++).

### Components

1.  **Orchestrator & ML (Python 3.10+)**
    *   **Role:** Request handling, pipeline orchestration, ML inference (ranking), high-level logic.
    *   **Libraries:** `FastAPI` (API), `Pydantic` (Data models), `PyTorch` (Learning), `numpy`.

2.  **Fetcher (Rust) - *Native Component to be implemented first***
    *   **Role:** High-concurrency crawling, DNS resolution, TLS, Politeness enforcement.
    *   **Libraries:** `reqwest` (HTTP), `tokio` (Async runtime), `pyo3` (Python bindings) OR HTTP Sidecar.
    *   **Rationale:** Python's asyncio is good, but Rust provides superior control over memory and thread safety at massive scale (5k+ fetches/sec).

3.  **Indexing (Hybrid)**
    *   **Metadata:** `SQLite` (Dev) / `PostgreSQL` (Prod).
    *   **Vectors:** `FAISS` (CPU/Embedded for Dev, GPU/Cluster for Prod).
    *   **Lexical:** `Tantivy` (Rust-based) or `Whoosh` (Python) for Dev; `Elasticsearch` or `MeiliSearch` for Prod. *Decision for Dev:* We will use `Whoosh` or a simple Inverted Index in Python for the immediate "Proof of Life", but verify architecture allows swapping for a C++/Rust engine.

4.  **Storage**
    *   **Object Store:** Local Filesystem (Dev) / S3 (Prod).
    *   **KV Store:** `SQLite` (Dev) / `RocksDB` (Prod).

5.  **Messaging**
    *   `asyncio.Queue` / `multiprocessing.Queue` (Dev).
    *   `Kafka` / `RabbitMQ` (Prod).

## Implementation Strategy

1.  **Phase 1: Proof of Life (Python-only fallback allowed)**
    *   Build the Simulated Web to generate traffic.
    *   Build a Python-based pipeline to verify data flow: Fetch -> Parse -> Index -> Search.

2.  **Phase 2: Native Optimization**
    *   Replace the Python fetcher with the **Rust Fetcher**.
    *   Benchmark the difference.

3.  **Phase 3: Acceptance**
    *   Run full load tests against the Sim Web using the Rust Fetcher.
