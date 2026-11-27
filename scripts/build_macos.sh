#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build/macos -DCMAKE_BUILD_TYPE=Debug -DMACSLANG_DEFAULT_TARGET=macos-arm64
cmake --build build/macos -j 4
ctest --test-dir build/macos --output-on-failure
printf '\nCompilador disponível em: %s/build/macos/macsc\n' "$(pwd)"
