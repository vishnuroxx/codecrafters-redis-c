I built a toy Redis clone that's capable of handling
basic commands like `PING`, `SET` and `GET`.

# Benchmarks

`SET` and `GET` performance of this server compared with a real `redis-server`,
measured with `redis-benchmark` on a MacBook Air, with client and server on the
same machine.

## Summary

- **1 to 100 clients (100,000 requests):** both servers had about the same
  throughput, levelling off at about 54,000 requests per second from 10 clients.
- **1,000,000 requests with 4 benchmark threads:** real Redis was about 1.8 to
  1.9 times faster. The cause of this gap has not been identified.

Matching throughput does not show that the two servers are equally fast. Both
levelling off at the same figure suggests the limit was outside the server.

## How to reproduce

```sh
# This server (port 6379)
mkdir -p build && cc -O2 -std=c2x src/*.c -o build/redis -lm && ./build/redis

# Real Redis (port 6380, snapshots off), in another terminal
redis-server --port 6380 --save ""

# Benchmark: use -p 6379 or -p 6380
redis-benchmark -p 6379 -t set,get -n 100000 -c 50
redis-benchmark -p 6379 -t set,get -n 1000000 -c 50 --threads 4
```

`redis-benchmark` warns `Could not fetch server CONFIG` against this server
because `CONFIG` is not implemented.

The compiler flags used for the server in the runs below were not recorded.

## Results: 100,000 requests, 1 to 100 clients

Recorded before the per-request memory leaks were fixed. 3-byte values,
keep-alive on, one run each.

### Throughput (requests per second, higher is better)

| Clients | SET: Redis | SET: this server | GET: Redis | GET: this server |
| ------: | ---------: | ---------------: | ---------: | ---------------: |
|       1 |     22,789 |           22,836 |     22,640 |           22,482 |
|      10 |     53,821 |           53,996 |     53,763 |           53,937 |
|      50 |     54,083 |           54,466 |     54,083 |           54,025 |
|     100 |     53,967 |           54,259 |     54,025 |           54,675 |

### Latency (ms, p50 / p99 / max, lower is better)

| Clients | SET: Redis            | SET: this server      | GET: Redis            | GET: this server      |
| ------: | --------------------- | --------------------- | --------------------- | --------------------- |
|       1 | 0.039 / 0.055 / 0.207 | 0.039 / 0.055 / 0.231 | 0.039 / 0.055 / 0.119 | 0.039 / 0.055 / 0.239 |
|      10 | 0.183 / 0.223 / 1.615 | 0.183 / 0.231 / 1.199 | 0.183 / 0.215 / 0.511 | 0.183 / 0.215 / 0.687 |
|      50 | 0.903 / 1.063 / 7.111 | 0.895 / 1.039 / 4.559 | 0.919 / 0.991 / 2.239 | 0.831 / 0.991 / 1.119 |
|     100 | 1.799 / 3.415 / 9.111 | 1.751 / 2.175 / 4.895 | 1.815 / 2.943 / 3.487 | 1.575 / 1.767 / 1.959 |

## Results: 1,000,000 requests, 50 clients, 4 benchmark threads

Recorded after the leak fixes. One run each.

| Metric              | SET: Redis | SET: this server | GET: Redis | GET: this server |
| ------------------- | ---------: | ---------------: | ---------: | ---------------: |
| Requests per second |     51,277 |           27,207 |     48,188 |           27,208 |
| Total time (s)      |      19.50 |            36.76 |      20.75 |            36.75 |
| p50 latency (ms)    |      0.967 |            1.759 |      1.023 |            1.751 |
| p95 latency (ms)    |      1.031 |            2.015 |      1.087 |            2.007 |
| p99 latency (ms)    |      1.047 |            2.351 |      1.127 |            2.327 |
| Max latency (ms)    |      7.647 |            3.735 |      3.103 |            3.279 |

## Earlier run

An earlier run gave much lower figures for both servers. Its client and request
counts were not recorded, so it is not comparable with the tables above.

| Test | Server      | Requests per second |   avg |   min |   p50 |   p95 |   p99 |   max |
| ---- | ----------- | ------------------: | ----: | ----: | ----: | ----: | ----: | ----: |
| SET  | Redis       |              29,326 | 1.693 | 1.400 | 1.647 | 1.895 | 1.943 | 6.527 |
| SET  | This server |              28,321 | 1.725 | 0.840 | 1.711 | 1.967 | 2.023 | 3.623 |
| GET  | Redis       |              29,036 | 1.708 | 1.424 | 1.663 | 1.919 | 2.311 | 3.495 |
| GET  | This server |              28,466 | 1.592 | 0.104 | 1.671 | 1.935 | 1.991 | 2.327 |

Latencies are in milliseconds.

## Limitations

- Each configuration was run once, so small differences may be noise.
- The benchmark reused a single key with a 3-byte value, so these figures do not
  measure how the cache behaves with many keys (it has 100 slots).
- Pipelining is not supported by this server and was not tested.
