#!/usr/bin/env bash
set -euo pipefail

# Determine directories
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CURRENT_DIR="$(pwd)"

echo "SCRIPT_DIR: ${SCRIPT_DIR}"
echo "CURRENT_DIR: ${CURRENT_DIR}"

cd "${SCRIPT_DIR}"

# Clean previous build artifacts
if [ -d build ]; then
  rm -rf build
fi
if [ -d bin ]; then
  rm -rf bin
fi

# Create build directory
mkdir -p build
cd build

# Generate build system
cmake ..

# Build (Release configuration if supported by generator)
cmake --build . --config Release

# Return to original directory
cd "${CURRENT_DIR}"

