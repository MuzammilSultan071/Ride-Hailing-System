# What the benchmark measured

**Result** — At two workers on the trips workload, fine-grained locking delivered a median of 207,942 tasks/s versus 119,793 for the global mutex. At eight workers the order reversed, with 41,120 versus 132,694. For that eight-worker run, median fine-grained p95 was 3.05 ms compared with 0.74 ms for global locking. There is no general speedup claim. A good first production-design question is whether the added synchronization complexity earns its cost on a representative workload.

## Experiment

Linux x86-64 shared runner, Intel Xeon Platinum 8573C as reported by the host, 9 available processing units reported by nproc, GCC 14.2, C++20, -O2 and pthreads. No core pinning, dedicated hardware, warm-up, or control over scheduling. Each combination runs in a separate process. Three repetitions per cell give descriptive medians only. Scheduling and host load can vary. See [raw CSV](results.csv).

- **Global** serializes all engine calls using one mutex. **rw** allows simultaneous earnings reads and exclusive writes. **Fine** permits concurrent operations on different passengers and neighborhoods. All modes use the same node-latched trees and worker queue. One worker is a queued sequential baseline, without a direct timing comparison to the old C executable.
- **Trips** submits 20,000 tasks. Each books and immediately finishes one unique passenger-driver pair. **Reads** submits 16,000 earnings queries and 4,000 book-and-finish tasks. Drivers are 20 units apart. The controlled layout allows every booking to succeed. It deliberately omits hotspot competition, which the barrier tests cover separately.
- One producer, bounded FIFO of 64 and futures. Timed from submission start to waiting for all jobs. Each task's latency begins before submission, includes queue backpressure and ends at the worker after execution. P95 is the nearest rank. App lock time is the measured acquisition interval for gate, global, passenger and cell locks, including timer overhead. It excludes internal tree latches and queue mutexes.
- Peak RSS is Linux getrusage for the whole process through the timed phase, including setup and retained futures. The throughput excludes registration, final audit, disk persistence, network and user interaction. No single figure represents real-world ride capacity.
- 90 processes × 20,000 tasks = 1.8 million tasks, including 1.08 million simulated trip lifecycles. Each run checks counts, driver uniqueness, correct pairing, completion and invariants. The final error column is zero on successful validation. A failed audit stops the script instead of producing a passing row.
- The increasing trip IDs concentrate insertions on the right edge of the B+ tree. Queue overhead, tree contention, allocation and scheduling are plausible bottlenecks. The application lock timer alone cannot identify the cause. Profile before optimizing.

## Median of three trials per column

| Mix | Workers | Policy | Tasks/s | Mean µs | P95 µs | App lock µs | Peak MiB |
|---|---:|---|---:|---:|---:|---:|---:|
| reads | 1 | fine | 306,534 | 177.2 | 316.6 | 0.13 | 7.8 |
| reads | 1 | global | 274,313 | 193.8 | 402.7 | 0.05 | 7.8 |
| reads | 1 | rw | 298,114 | 187.9 | 334.9 | 0.05 | 7.8 |
| reads | 2 | fine | 401,623 | 117.7 | 211.6 | 0.69 | 7.8 |
| reads | 2 | global | 358,496 | 144.5 | 254.8 | 1.52 | 7.8 |
| reads | 2 | rw | 240,592 | 250.4 | 438.8 | 3.82 | 7.8 |
| reads | 4 | fine | 152,348 | 76.7 | 180.8 | 1.88 | 7.8 |
| reads | 4 | global | 193,298 | 145.7 | 314.2 | 3.86 | 7.8 |
| reads | 4 | rw | 158,156 | 387.2 | 881.0 | 15.97 | 7.8 |
| reads | 8 | fine | 81,602 | 37.7 | 143.6 | 2.81 | 7.4 |
| reads | 8 | global | 164,857 | 154.6 | 359.6 | 11.15 | 7.4 |
| reads | 8 | rw | 93,581 | 544.7 | 2263.5 | 55.57 | 7.5 |
| reads | 16 | fine | 99,454 | 24.3 | 109.2 | 2.86 | 7.4 |
| reads | 16 | global | 101,323 | 158.7 | 537.5 | 29.77 | 7.5 |
| reads | 16 | rw | 143,391 | 379.6 | 1186.4 | 75.97 | 7.4 |
| trips | 1 | fine | 129,501 | 437.3 | 994.4 | 0.26 | 20.4 |
| trips | 1 | global | 175,221 | 323.5 | 561.3 | 0.08 | 20.4 |
| trips | 1 | rw | 186,325 | 323.3 | 574.5 | 0.08 | 20.4 |
| trips | 2 | fine | 207,942 | 290.8 | 546.2 | 0.32 | 20.3 |
| trips | 2 | global | 119,793 | 504.1 | 819.9 | 5.65 | 20.4 |
| trips | 2 | rw | 157,850 | 397.9 | 585.0 | 4.39 | 20.3 |
| trips | 4 | fine | 47,860 | 1375.5 | 2392.4 | 0.54 | 20.1 |
| trips | 4 | global | 127,785 | 425.6 | 755.0 | 13.98 | 20.1 |
| trips | 4 | rw | 142,472 | 440.8 | 639.7 | 13.93 | 20.3 |
| trips | 8 | fine | 41,120 | 1468.0 | 3052.5 | 0.44 | 19.9 |
| trips | 8 | global | 132,694 | 469.5 | 738.7 | 35.82 | 19.9 |
| trips | 8 | rw | 112,162 | 533.0 | 865.0 | 40.56 | 20.0 |
| trips | 16 | fine | 66,276 | 1186.8 | 2742.6 | 0.49 | 20.0 |
| trips | 16 | global | 112,686 | 551.2 | 1106.1 | 94.96 | 20.3 |
| trips | 16 | rw | 125,260 | 555.8 | 1037.8 | 94.39 | 20.3 |

## Correctness evidence

The test binary compares 1,500 grid queries with a full search as drivers move, checks a shuffled 10,000-key tree and a separate concurrent 10,000-key tree, then exercises snapshot recovery, invalid inputs and ties. Each locking policy runs 50 rounds of 16 simultaneous claims and 16 simultaneous completion attempts. Exactly one must succeed in each race. A separate test covers simultaneous requests by the same passenger. A final batch submits 12,000 tasks with location changes, reads and snapshots. The timeout bounds the test run. Passing does not prove all possible schedules are correct.

The optimized, ThreadSanitizer and AddressSanitizer plus UndefinedBehaviorSanitizer builds passed. LeakSanitizer could not operate under this runner's tracing restrictions, so leak checks remain unverified. See [run log](checks.txt).
