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

# Build and install into current python environment
maturin develop

echo "Rust fetcher built and installed!"
