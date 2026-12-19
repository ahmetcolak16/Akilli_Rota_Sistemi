#!/usr/bin/env bash
set -euo pipefail

# Linux / CI Sanitizer script (AddressSanitizer + UndefinedBehaviorSanitizer + optional Valgrind)
# Do NOT push to GitHub unless explicitly authorized.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p build/sanitizers

CORE_SRCS="graph.c data.c cost.c heap.c indexed_heap.c result.c dijkstra_array.c dijkstra_heap.c dijkstra_indexed.c dijkstra_bidirectional.c csr_graph.c route_workspace.c dijkstra_csr.c"
TEST_SRCS="tests/test_suite.c tests/reference_oracle.c"

echo "=== [1/2] ASan + UBSan build & run ==="
gcc -std=c99 -Wall -Wextra -Wpedantic -O1 -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I. -Itests $TEST_SRCS $CORE_SRCS \
    -o build/sanitizers/test_suite_asan -lm
./build/sanitizers/test_suite_asan

echo "=== [2/2] Valgrind (if installed) ==="
if command -v valgrind >/dev/null 2>&1; then
    gcc -std=c99 -O1 -g -I. -Itests $TEST_SRCS $CORE_SRCS \
        -o build/sanitizers/test_suite_valgrind -lm
    valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 \
        ./build/sanitizers/test_suite_valgrind
else
    echo "Valgrind not installed; skipping."
fi
