# Sim-to-Prod Mapping

## Overview
AION v3 is designed to scale linearly. The metrics observed in the Sandbox (Simulated Web) can be extrapolated to Production hardware using the following ratios.

## Scaling Factors

| Metric | Sim (Sandbox) | Prod (Target) | Scaling Factor |
| :--- | :--- | :--- | :--- |
| **Throughput** | ~50 pages/sec (1 process) | 5,000 pages/sec | 100x |
| **Latency** | ~2 ms (SQLite) | ~150 ms (Network+DB) | N/A (Prod has net overhead) |
| **Index Size** | 10k docs | 1B+ docs | 100,000x |

## Production Hardware Requirements

To achieve 5,000 fetches/sec and sub-second search over 1B documents:

1.  **Crawler Cluster**:
    *   **Role**: Fetch, Parse, Extract.
    *   **Unit**: 1 Standard Node (8 vCPU, 16GB RAM) ≈ 500 fetches/sec.
    *   **Count**: **10 Nodes** + 2 Spares.

2.  **Vector Search (Milvus/FAISS)**:
    *   **Role**: Semantic Retrieval.
    *   **Capacity**: ~20M vectors per 16GB RAM (HNSW, quantized).
    *   **Count**: **50 Nodes** (Memory-optimized) for 1B vectors.
    *   **Alternative**: DiskANN on NVMe SSDs (Requires fewer nodes, e.g., 5-10).

3.  **Metadata Store (PostgreSQL/RocksDB)**:
    *   **Role**: Storage of URL, Title, Snippet.
    *   **Storage**: 1B docs * 1KB avg = 1TB.
    *   **Count**: **3 Nodes** (High IOPS SSD, Sharded).

## Bottleneck Analysis

*   **Network**: 5,000 pages/sec * 100KB = 500 MB/s (4 Gbps). Requires 10Gbps uplink.
*   **Politeness**: The bottleneck is often the *target site*, not AION. Distributed IP rotation is required.
*   **Parsing**: JS rendering (Playwright) is 100x slower than HTML parsing. Strategy: Only render top 5% of sites.

## Sandbox validation
In the sandbox, we verified the logic using `src/rust_fetcher` and `SimpleIndexer`. The throughput was limited by the single-process Python loop. In prod, the `rust_fetcher` will run in a worker pool.
