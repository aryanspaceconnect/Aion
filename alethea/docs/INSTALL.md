# Installing and Running Alethea

## Prerequisites
*   **C++ Compiler:** `g++` (GCC 10+) or `clang++`.
*   **TypeScript:** `npm` and `tsc` for dashboard compilation.
*   **OS:** Linux (Recommended), macOS, or Windows (WSL).

## Installation

### 1. Build the Engine
From the root directory:
```bash
# Compile the engine
g++ -std=c++20 alethea/src/main.cpp alethea/src/service/Service.cpp alethea/src/net/HttpServer.cpp -I aion_v2/net/include -I aion_v2/libaion/include -o alethea_engine -lpthread
```

### 2. Build the Dashboard
```bash
# Compile TypeScript to JavaScript
tsc alethea/dashboard/app.ts
```
*Note: Ensure `alethea/dashboard/app.js` is created.*

### 3. Setup Data Directory
```bash
mkdir -p data/pages
```

## Running

Start the engine daemon:
```bash
./alethea_engine
```
You should see:
`[Alethea] Daemon Running on :8080. Press Ctrl+C to stop.`

## Usage

1.  Open your web browser.
2.  Navigate to `http://localhost:8080`.
3.  You will see the **Alethea Dashboard**.
4.  Toggle the "AI Layer" switch.
5.  Type `crawl http://example.com` and hit Send.
6.  Watch the "Crawled" metric increment and check `data/pages` for the saved HTML.

## Troubleshooting

*   **Port in Use:** If 8080 is taken, modify `Service.cpp` to use a different port and rebuild.
*   **Permission Denied:** Ensure you have write permissions for the `data/` directory.
*   **Compilation Errors:** Verify you are using C++20 (`-std=c++20`).
