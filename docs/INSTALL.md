# AION v3 Installation Manual

## 1. Overview
AION v3 is a World Information Navigation Engine. This manual guides you through setting up a **Development Environment** on your local machine using the "Dev Profile". This profile uses lightweight, embedded components (like SQLite and local files) instead of heavy server clusters, so you can run it on a standard laptop.

## 2. Prerequisites

### Windows
1.  **Git**: [Download Git](https://git-scm.com/download/win).
2.  **Python 3.10+**: [Download Python](https://www.python.org/downloads/). Ensure you check "Add Python to PATH".
3.  **Rust**: [Download Rust](https://www.rust-lang.org/tools/install). Run `rustup-init.exe`.
4.  **Docker**: [Download Docker Desktop](https://www.docker.com/products/docker-desktop/).

### macOS
1.  **Homebrew** (if not installed):
    ```bash
    /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    ```
2.  **Dependencies**:
    ```bash
    brew install git python3 rust docker
    ```

### Linux (Ubuntu/Debian)
```bash
sudo apt update
sudo apt install -y git python3 python3-pip python3-venv cargo docker.io docker-compose-v2
```

## 3. Quickstart

1.  **Clone the Repository**:
    ```bash
    git clone https://github.com/your-org/aion-v3.git
    cd aion-v3
    ```

2.  **Setup Development Environment**:
    ```bash
    # This script creates a python virtual environment and installs dependencies
    ./scripts/setup_dev_env.sh
    ```

3.  **Run the Pipeline**:
    ```bash
    # This spins up a "Simulated Web" and crawls it
    ./scripts/run_dev_pipeline.sh
    ```

## 4. Key Terms

*   **Crawler**: A program that "browses" the web automatically to download pages.
*   **Index**: A database organized to allow very fast searching of text.
*   **Vector Search**: A way to search by "meaning" rather than just matching keywords, using numbers (vectors) to represent concepts.
*   **Simulated Web**: A fake internet running on your computer used to test the crawler safely and quickly.

## 5. Troubleshooting

*   **Port Conflicts**: If you see "Address already in use", ensure nothing is running on ports 8000 or 8080.
*   **Permission Denied**: On Linux/Mac, you might need to run `chmod +x scripts/*.sh`.
