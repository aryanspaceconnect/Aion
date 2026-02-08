#!/bin/bash
set -e

echo "[AION BUILD] Creating virtual environment..."
python3 -m venv .venv
source .venv/bin/activate

echo "[AION BUILD] Installing dependencies..."
pip install maturin

echo "[AION BUILD] Building Rust modules..."
cd rust_gateway
maturin develop
echo "[AION BUILD] Success."
