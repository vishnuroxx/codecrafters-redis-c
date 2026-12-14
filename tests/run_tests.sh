#!/bin/sh
# Builds and runs the cache tests (separate from the main redis build).
cd "$(dirname "$0")" || exit 1
cc -std=c2x -Wall -o test_cache test_cache.c ../src/cache.c ../src/cache_clock.c ../src/respEncoder.c -lm && ./test_cache
