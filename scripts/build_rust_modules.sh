#!/bin/bash
# scripts/build_rust_modules.sh

set -e

echo "Building Rust modules..."

# Install maturin if needed
if ! command -v maturin &> /dev/null; then
    echo "Installing maturin..."
    pip install maturin
fi

cd src/rust_fetcher

# Clean previous builds to avoid installing old wheels
rm -rf target/wheels

# Build release wheel
# This creates target/wheels/ inside src/rust_fetcher/
maturin build --release

# Install the wheel into the current Python environment (system or venv)
# The glob handles version changes automatically
pip install target/wheels/*.whl --force-reinstall

echo "Rust fetcher built and installed!"
