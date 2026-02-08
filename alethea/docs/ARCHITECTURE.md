# Alethea Engine Architecture

## Overview
Alethea is a locally deployed, self-contained search engine and intelligence service. It runs as a persistent daemon (`alethea_engine`) and is controlled via a local HTTP API and a web-based Dashboard.

## Layers

### 1. Service Layer (`src/service`)
*   **AletheaService:** The main application class. Manages the lifecycle of workers and the API server.
*   **ServiceController:** Handles signal processing (SIGINT/SIGTERM) for graceful shutdown.
*   **MetricsManager:** A thread-safe singleton tracking system stats (CPU, RAM) and engine KPIs (Crawled URLs, Index Size).

### 2. Networking Layer (`src/net`)
*   **HttpServer:** A multi-threaded, non-blocking HTTP server built on standard sockets. Exposes the API and serves the Dashboard.
*   **IronWire:** A custom binary protocol (`src/net/ironwire`) designed for high-performance internal communication between modules.

### 3. Core Engine (`src/core`)
*   **Workers:**
    *   `CrawlerWorker`: Fetches web pages using `HttpClient` and stores them via `DocumentStore`.
    *   `IndexerWorker`: Processes stored documents (Stub implementation for Phase 1-5).
*   **DocumentStore:** Manages local disk storage of crawled content (`data/pages/`).
*   **HttpClient:** A basic HTTP 1.1 client for fetching web content.

### 4. Interface (`dashboard/`)
*   A TypeScript/HTML/CSS Single Page Application (SPA).
*   Polls `/metrics` every second.
*   Sends commands to `/crawl/start` and `/ai/command`.

### 5. AI Layer (`src/ai`)
*   **CommandInterpreter:** Parses natural language inputs (e.g., "Crawl google.com") into structured engine commands.
*   Designed to be extensible with local LLM inference (GGUF) in future versions.

## Data Flow
1.  **User** interacts with the **Dashboard**.
2.  **Dashboard** sends HTTP POST to `alethea_engine` (e.g., `/ai/command`).
3.  **HttpServer** routes the request to the appropriate handler.
4.  **Handler** parses the command and signals the **CrawlerWorker**.
5.  **CrawlerWorker** wakes up, fetches the URL, and saves it to disk.
6.  **MetricsManager** updates atomic counters.
7.  **Dashboard** polls `/metrics` and updates the UI in real-time.
