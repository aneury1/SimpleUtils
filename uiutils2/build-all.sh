#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build -DUIUTILS_ENABLE_OPENGL="${UIUTILS_ENABLE_OPENGL:-ON}" -DUIUTILS_BUILD_EXAMPLES=ON -DUIUTILS_BUILD_TESTS=ON "$@"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
