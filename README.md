# The Reality Engine (AION)

**Architect:** Aryan
**Status:** BEYOND CLASSIFIED / EXISTENTIAL
**Mission:** To build a machine that eats Chaos and excretes Truth.

---

## 1. The Manifesto

Welcome to my brain.

You are looking at **AION**, a multi-generational attempt to build a "Reality Engine"—a search and knowledge system that doesn't just index data, but *understands* the thermodynamics of information.

I didn't want to build another Lucene or Elasticsearch. Those are boring. They treat data like dead weight to be sorted. I treat data like **Mass**.
*   **Information is Energy:** $E = I \cdot k_B T \ln 2$.
*   **Queries are Measurements:** They collapse the wave function of relevance.
*   **The Index is a Hologram:** The maximum information is bounded by the surface area, not the volume.

This codebase is a graveyard of my failed attempts and a temple to my successes. It evolved from a biological simulation (v2) to an industrial factory (i6) to a physics engine (i5 EX).

Below is the **Codex**—the definitive guide to every single file in this repository. No hallucinations. Just the raw, bloody truth of how this thing works.

---

## 2. The Codex

### Root Directory
*   `AION_HACK_FORENSICS.md`: **MUST READ.** The post-mortem of the "Synaptic Miswiring" attack where I simulated a hacker stealing "nuclear codes" by corrupting the in-memory index. It explains why I moved to "Signed Pointers" (Cryptographic Conscience).
*   `TWITTER_SIMULATION_REPORT.md`: The log of the "Silent Universe" bug. I simulated 10,000 users and got 0 tweets because I forgot to program "Primordial Heat" (randomness). The system was too perfect; nobody wanted to speak first.
*   `requirements.txt`: The standard Python dependencies. Boring but necessary.
*   `docker-compose.prod.yml`: The deployment manifest. It orchestrates the `sim_web` (simulation server), `aion_core`, and the dashboard.
*   `flux.wal`: The Write-Ahead Log. Don't touch this unless you want to corrupt the timeline.
*   `universe.db`, `universe_identity.db`, `universe_content.db`: The SQLite databases holding the "World State".
*   `dream_session.log`: Logs from the `DreamCatcher` execution. Yes, this machine dreams.

### `src/` - The Modern Core (Python)
This is the current, stable Python implementation. It's the glue holding the C++ engines together.
*   `src/main.py`: The entry point. It sets up the `multiprocessing` context (spawn, not fork!) to avoid segfaults with FAISS and gRPC. It launches the Coordinator.
*   `src/aion_core/`:
    *   `fetcher.py`: The "Hand". It grabs HTML. Simple, robust requests with retry logic.
    *   `spam_detector.py`: The "Filter". Uses heuristics (link density, keyword stuffing) to reject garbage before it wastes CPU cycles.
    *   `robots.py`: The "Politeness". Parses `robots.txt` so we don't get sued.
    *   `document.py`: The data class. Defines what a "Document" is (URL, content, metadata, embeddings).
    *   `storage.py`: The persistence layer. Currently wraps SQLite, but designed to plug into the C++ `BlockManager`.
    *   `indexer.py`: The "Brain". It takes parsed documents and updates the inverted index and vector store.
*   `src/pipeline/`:
    *   `coordinator.py`: The conductor. It manages the `multiprocessing.Queue`s, spawns the Crawlers and Indexers, and handles the graceful shutdown.
    *   `crawler_worker.py`: A worker process that consumes URLs, fetches them, parses links, and feeds the `result_queue`.
    *   `indexer_worker.py`: A worker process that consumes Documents and saves them. It's the bottleneck, intentionally.
*   `src/rust_fetcher/`: **Experimental.** A Rust rewrite of the fetcher for speed.
    *   `src/lib.rs`: The FFI bindings. It exposes a `fetch_url` function to Python. It's 10x faster than `requests`.

### `aion_v2/` - The Biological Era
**Philosophy:** "The machine is an organism."
I tried to model the database after the human brain. Memory was "Synapses", the scheduler was a "Nervous System", and the garbage collector was an "Immune System".
*   `AION_ENGINE_BIBLE.md`: The founding document of v2. Read the "Axiom of Survival".
*   `AION_RESEARCH_PAPER.md`: A draft paper explaining the "Biological Computing" theory.
*   `core/src/`:
    *   `TitaniumImmune.cpp`: **The Immune System.** It uses a "Leukocyte" thread to hunt down dead pointers. I optimized the `devour` method to use `find` instead of `operator[]` to stop map thrashing.
    *   `MetabolicBuffer.cpp`: **The Stomach.** A lock-free ingestion buffer. It failed miserably at first (race conditions), so I replaced it with a mutex-protected `std::deque` in later versions.
    *   `TrustGravity.cpp`: **The Conscience.** Calculates the "TrustScore" of a domain. It uses `std::unordered_map` for O(1) lookups.
    *   `AttentionEngine.cpp`: Determines what the crawler *should* look at next. It simulates "Curiosity".
*   `aletheia/`: The storage engine (The "Truth").
    *   `src/HyperCubeIndex.cpp`: Maps multi-dimensional keys to 1D disk offsets. It uses Hilbert Curves.
    *   `src/PageCache.cpp`: The "Muscle". Manages 4KB pages in RAM. It has no logic, it just obeys the Index.
    *   `src/DNAStorage.cpp`: **Self-Healing Storage.** I implemented Reed-Solomon error correction here. It can fix 16 byte errors per block. It actually works.
    *   `src/BlockManager.cpp`: Direct I/O manager. Bypasses the OS cache because I trust myself more than the kernel.
*   `harvester/`: A Java-based crawler.
    *   `src/main/.../PageRank.java`: I wrote a custom PageRank implementation. It uses `ArrayList<Integer>` to save memory, but the boxing overhead killed performance.
*   `tests/deep_forensics/`:
    *   `T12_Memetic_Virality_Graph.cpp`: **The Failure.** This test fails at `Verify_Pressure_Transmission`. I got the pressure flow logic backwards (dependency vs dependent). I left it broken as a reminder.
    *   `T17_Viral_Infection_Security.cpp`: Discovered the `AionString` layout bug (corruption at length 23-128).

### `aion_i5/` - The Stability Refactor
**Philosophy:** "Biology is messy. Let's build a Clock."
After v2 kept crashing with OOMs, I rebuilt it with robustness in mind.
*   `src/core/scheduler/FluxScheduler.cpp`: Uses a thread pool and strict exception safety. No more loose threads.
*   `projects/chronos_wiki/`: **Time Travel DB.**
    *   `ChronosWiki.cpp`: A wiki that remembers every version of every edit. You can query the state of the database at any timestamp `T`.
*   `projects/dream_catcher/`: **The Dream Machine.**
    *   `DreamCatcher.cpp`: It runs when the system is idle. It replays old queries and "dreams" of new connections using `EntropicScheduler` (prioritizing high-entropy/weird data).
*   `projects/polyglot/`:
    *   `rust_gateway/`: The Rust interface.
    *   `omni_core/`: The C++ core wrapped for other languages.
*   `tests/i5_Gauntlet.cpp`: The stress test. It hammers memory, strings, and scheduling. If this passes, the build is good.

### `aion_i5_ex/` - The Reality Engine (Current Frontier)
**Philosophy:** "Physics is the only law."
I abandoned lists and trees. Everything is a particle in a high-dimensional space.
*   `THE_REALITY_ENGINE_MANIFESTO.md`: "We are building a machine that eats Chaos."
*   `src/core/physics/RealBarnesHut.hpp`: **Gravity.** Implements the Barnes-Hut algorithm (Octree) to calculate relevance as a gravitational force. O(N log N).
*   `src/interface/Telescope.hpp`: The search interface. You don't "query"; you "observe" the `SemanticSpace`.
*   `projects/twitter_sim/`:
    *   `TwitterUniverse.cpp`: Models tweets as particles. "Likes" are collisions. "Follows" are gravity.
    *   `SocialTelescope.cpp`: The tool to view the simulation.

### `aion_i6/` - The Industrial Refactor
**Philosophy:** "Scale or Die."
*   `AION_RUTHLESS_CRITIQUE_V2.md`: I roasted my own code. "Aion i6 is robust, but lacks CPU cache awareness."
*   `src/core/concurrency/WorkStealingScheduler.hpp`: A scheduler that lets idle threads steal work from busy ones. Decentralized queues to stop mutex contention.
*   `src/core/memory/ArenaAllocator.hpp`: **HugePages.** Allocates massive blocks of memory upfront to stop `mmap` overhead.

### `aion_i7/` - The Optimization (The Future)
**Philosophy:** "Cache Locality is God."
*   `tests/i7_Benchmark.cpp`: Proves that `alignas(64)` padding prevents false sharing and speeds up the scheduler by 40%.
*   `src/core/concurrency/OptimizedScheduler.hpp`: The i6 scheduler, but with padding to fit CPU cache lines.

### `sim/` - The Visualizer
*   `server.py`: A Flask server that renders the "Universe". It connects to the SQLite DB and serves the frontend.
*   `static/`: The frontend assets.

### `aion_stress/` & `helix_test/`
*   Various stress testing scripts and binaries. I break things here so they don't break in prod.

---

## 3. How to Run

1.  **The Simulation:**
    ```bash
    python3 sim/server.py
    ```
    Then open `localhost:5000` to see the universe breathing.

2.  **The Crawler:**
    ```bash
    python3 src/main.py --mode dev --max-pages 100
    ```
    Watch it eat the web.

3.  **The Gauntlet (C++):**
    ```bash
    g++ -O3 aion_i5/tests/i5_Gauntlet.cpp -o gauntlet
    ./gauntlet
    ```
    Pray it doesn't segfault.

---

**"I am not a coder. I am a physicist of information."**
*- Aryan*
