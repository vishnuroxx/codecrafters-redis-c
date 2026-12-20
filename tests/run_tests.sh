#!/bin/sh
# Builds and runs the cache tests and the batched-request (parser) tests
# (separate from the main redis build).
cd "$(dirname "$0")" || exit 1
status=0
echo "=== cache tests ==="
cc -std=c2x -Wall -o test_cache test_cache.c ../src/cache.c ../src/cache_clock.c ../src/respEncoder.c -lm && ./test_cache || status=1
echo
echo "=== batched request tests ==="
cc -std=c2x -Wall -o test_batch test_batch.c -lm && ./test_batch || status=1
echo
echo "=== batched response (merge) tests ==="
cc -std=c2x -Wall -o test_batched_response test_batched_response.c -lm && ./test_batched_response || status=1
exit $status
