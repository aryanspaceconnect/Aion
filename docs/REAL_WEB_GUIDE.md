# AION v3 - Real Web Crawler Guide

This guide explains how to configure AION v3 to crawl the real internet, download images, and respect crawling etiquette.

## ⚠️ Warning
Crawling the real web consumes significant bandwidth and disk space. You are responsible for following laws and terms of service.

## 1. Quick Start (Real Web Profile)

1.  **Configure your User Agent**:
    Edit `configs/profiles/real_web.yaml` (created below) to identify yourself.
    ```yaml
    user_agent: "AIONBot/3.0 (+http://your-website.com/bot)"
    ```

2.  **Run the Crawler**:
    To crawl `http://example.com` and follow links for 50 pages:
    ```bash
    python3 src/main.py --config configs/profiles/real_web.yaml --max-pages 50
    ```

    *Note: The system will create `data/real/` directory for storage.*

## 2. Configuration Explained

### `configs/profiles/real_web.yaml`

```yaml
profile_name: real_web
crawl_images: true  # Set to false to save bandwidth
components:
  fetcher:
    type: rust_native  # Uses high-performance fetcher
    concurrency: 4
  indexer:
    type: faiss_sqlite
  storage:
    type: local_fs
    path: ./data/real
  sim_web:
    url: http://example.com  # The SEED URL to start from
```

## 3. Where is the data?

*   **Text Content**: Stored in `data/real/metadata.db` (SQLite) and `data/real/` (files).
*   **Images**: Stored in `data/real/` as `.bin` files (e.g., `hash_img_0.bin`).
*   **Vector Index**: `data/real/vector.index`.

## 4. Troubleshooting

*   **"Connection Refused"**: The site might be blocking you. Check `robots.txt`.
*   **"Disk Full"**: Images take space! Delete `data/real` to reset.
*   **"Segfault"**: Ensure you installed `faiss-cpu` correctly.

## 5. Scaling Limits

*   **This implementation**: Tested for ~10k pages on a single machine.
*   **Millions of pages**: You need to switch to `configs/profiles/prod.yaml` (PostgreSQL + Milvus) and run on a cluster.
