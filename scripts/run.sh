#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build
cmake --build build -j 2
exec ./build/job_queue --host 0.0.0.0 --port "${PORT:-8080}"
