# From the C program to a concurrent booking engine

**Goal** — Explain and demonstrate why two simultaneous requests cannot take the same driver, even while the booking index splits. Work through one row at a time. The archive contains the implementation for stages 1–8.

| Stage | Study and run | Move on when you can explain |
|---|---|---|
| 1 · C++ domain | Read Driver, Passenger, Trip and Snapshot in include/engine.hpp. Run the demo. | Why an active trip ID carries more information than a busy flag. |
| 2 · Ordered indexes | Trace BPlus in include/bplus.hpp. Read tree() in tests/tests.cpp. | Why a leaf separator stays in the right leaf and an internal separator moves up. |
| 3 · Dispatch | Read cell(), move(), book() and spatial(). | Why exactly nine candidate cells suffice and why the circle test remains necessary. |
| 4 · Atomicity | Follow Guard in Global mode and contention() with a 16-party barrier. | Why an atomic trip counter alone cannot reserve a driver. |
| 5 · Readers and workers | Compare Readers with Global. Trace submit(), worker() and stop() in include/pool.hpp. | What the two condition variables protect and why a worker releases the queue mutex before calling the engine. |
| 6 · Fine-grained synchronization | Trace Fine mode, then BPlus::insert() and get(). | Which requests can overlap and which must serialize. |
| 7 · Recovery and correctness | Read src/storage.cpp, tests/tests.cpp and run the three test targets. | How an active ride is restored and why duplicate completion cannot pay twice. |
| 8 · Measurement | Read src/bench.cpp and BENCHMARKS.md, then rerun locally. | Why more workers may increase latency and why a benchmark can pass while a business rule is wrong. |

**If time is short**, start with the demo, read book() and finish(), draw one B+ split on paper, then study contention() and one benchmark row. Rebuild one function yourself before using the project in interviews.

## What changed in the 1,071-line C version

Line references refer to the uploaded copy. The original 14 menu actions are available through commands, including explicit save and quit.

| Original location | Finding | C++ decision |
|---|---|---|
| 161–372 | Three AVL node types duplicate balancing. Mobile lookup walks the passenger tree. | One generic B+ implementation instantiated three times. A separate ordered set enforces mobile uniqueness. |
| 390–412 | Both subtrees are always visited in nearestHelper. | Index Cartesian cells separately and calculate exact squared distance. |
| 414–457 | Selection and marking busy are separate steps. The original is single-threaded. Adding threads directly would make this unsafe. | Protect the complete reservation and completion. One active ride per passenger is a new rule. |
| 458–557 | Earnings are recomputed, arrays hold 1,000 entries, driver ranking uses bubble sort. | Maintain paise totals, audit against history, use dynamic containers and partial sorting for three winners. |
| 578–629 | Physical deletion allows a driver ID to return with another name. | Retire the ID, remove from grid, keep historical identity. Busy drivers cannot retire. |
| 649–742 | Passenger ranges already benefit from AVL order. Unquoted names with spaces fail token-based reload. | Traverse linked leaves, quote names and check the snapshot before accepting it. |

The C menu accepts positive distances. The new console accepts at most two decimals. Completion uses positive hundredths as the completion marker, and integer paise for arithmetic. Equal distances choose the lower driver ID. The original traversal order could select a different tied driver. Pair-count ties use lexicographic driver and passenger ID order. Ranking excludes retired drivers.

## Why B+ for this workload

A B-tree could answer point queries too. B+ keeps record handles at one level. Internal nodes route by separator keys. Passenger ID intervals and ordered history descend once and then walk leaves. AVL also supports efficient ranges. The benefit here is a uniform scan path and a concrete way to study concurrent multiway splits. No speedup over AVL has been measured.

Try a maximum of three keys. Insert 10, 20, 30, 40. Before the fourth insertion, the full root becomes a left leaf [10] and a right leaf [20,30]. The new root routes keys greater than or equal to 20 to the right. Add 40 there. Scanning 15 through 35 returns 20 and 30. The application uses 31 keys per node, chosen for demonstration, with no claim of page-size tuning.

| Operation | Work excluding contention |
|---|---|
| Point lookup and insertion | Logarithmic height, bounded in-node shifts for fixed capacity |
| Range returning K rows | O(log N + K) |
| Pickup search | O(9 log(C+1) + M) for C occupied cells and M drivers in the neighborhood. Worst case all drivers. |
| Earnings lookup | O(log D + log(C+1)) in the current implementation |
| Snapshot | Linear copying, then validation uses ordered maps and sets. |

For negative coordinates C++ division truncates towards zero. The explicit floor correction puts -1 in cell -1. Two points separated by at most five in each axis can differ by at most one cell per axis. A corner like (4,4) is a candidate but fails 32 ≤ 25. This is a planar simulation. Uber's geographic H3 approach is useful background if the project later adopts GPS.

## Trace the critical section

1. In Fine mode acquire the shared gate. Registration, movement, retirement, scans and snapshots need the exclusive gate. This fixes the set of grid cells for a request.
2. Look up the passenger. Tree latches are released before waiting for a record lock. Lock the passenger and reject an existing active ride.
3. Visit occupied nearby cells in increasing (x,y) order. Keep earlier locks until the booking is published. By the final cell lock the earlier candidates are still valid. A second requester sharing a driver must pass through its cell mutex.
4. Allocate a unique ID, insert the trip and set both active IDs before releasing the locks. A concurrent completion can see the inserted trip's immutable identity but must acquire the passenger mutex before inspecting mutable state. Snapshot readers wait for the gate.
5. Finish takes the same passenger then the driver's current cell. It checks completion and both links, updates fare, earnings and frequency, and clears both links. A repeated finish returns -1.

There is no upgrade from shared to exclusive gate. No operation holds a tree latch while waiting for a passenger or cell. The worker queue lock never covers engine execution. This ordering avoids a circular wait within these operations. It does not promise fairness or immunity to starvation.

**Tree safety** — Lookups latch the next node before releasing the current one. Insertions exclusively latch downwards and split full children before descending. The stable root grows in place. Scans and validators require an external freeze. No concurrent physical deletion means no reader can follow a reclaimed node. Retired records still consume memory. Shared ownership keeps a record alive after lookup, while record synchronization protects its fields.

**Paper comparison** — Lehman and Yao (1981), pp. 650–670, use high keys and right links to recover from splits on a stale path. A reader in that model can move right when its target exceeds the old node's upper bound. The paper's page access assumptions do not make unsynchronized C++ vector reads safe. This implementation instead prevents stale descent using parent–child latches. Leaf links serve range traversal only. It is not a B-link implementation. PostgreSQL's implementation notes explain the additional challenges of shared buffers and scans.

## Reading order with a purpose

1. [CMU B+ tree project overview](https://15445.courses.cs.cmu.edu/spring2025/project2/) for the internal/leaf distinction and iterators. Compare its disk-backed requirements with this in-memory tree.
2. [OSTEP 29](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-locks-usage.pdf), [30](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-cv.pdf) and [32](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-bugs.pdf) for coarse locking, queue predicates and atomicity bugs.
3. [C++ Concurrency in Action, 2nd ed.](https://www.manning.com/books/c-plus-plus-concurrency-in-action-second-edition) chapters 2–4, 6, 9 and 11 for thread lifetime, shared data, futures, pools and testing. The full book may require purchase.
4. [CMU index concurrency notes, pp. 3–5](https://15445.courses.cs.cmu.edu/spring2025/notes/10-indexconcurrency.pdf) for latch coupling and safe nodes. Compare with the preemptive splits here.
5. Your uploaded p650-lehman.pdf, especially high keys, search and insertion, then [PostgreSQL nbtree notes](https://raw.githubusercontent.com/postgres/postgres/master/src/backend/access/nbtree/README) for a production comparison.
6. [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html) for race detection. [Uber H3](https://www.uber.com/blog/h3/) for the separate role of spatial indexing.

## Next independent changes

1. Instrument tree-latch waiting separately. Compare increasing trip IDs with randomly distributed insertions in a standalone index benchmark. Hold the key set constant. Test the prediction that the rightmost path receives most writes.
2. Add cancellation with the same lock order. Race cancellation against completion and verify exactly one terminal outcome. Change the snapshot version to encode the new state.
3. Measure snapshot cost as history grows before adding a write-ahead log. Test interruption between append, flush and checkpoint. For physical deletion, first implement redistribution and merge under an exclusive gate with randomized differential tests.
4. Only then consider B-link high keys and sibling navigation at every level. Specify reader synchronization and reclamation before changing the insertion protocol.

**Résumé wording after you can explain and reproduce it**

Built a C++20 ride-hailing simulator with three custom B+ tree indexes, grid-based dispatch and a bounded worker pool. Compared three locking policies across 1–16 workers and tested duplicate assignment and completion using 16 concurrent clients.
