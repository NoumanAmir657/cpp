# Counter Implementations — Benchmark & Analysis

Three concurrent counter implementations benchmarked with **2 threads × 2,000,000 increments = 4,000,000 total** on an unoptimized clang++ build.

## Compilation & Running

```bash
clang++ -o counter counter.cpp
clang++ -o sloppy_counter sloppy_counter.cpp
clang++ -o atomic_sloppy_counter atomic_sloppy_counter.cpp

./counter
./sloppy_counter
./atomic_sloppy_counter
```

---

## Benchmark Results

| Implementation         | Run 1 (ms) | Run 2 (ms) | Run 3 (ms) | Avg (ms) | Speedup vs Mutex |
|------------------------|-----------|-----------|-----------|----------|-----------------|
| `counter` (mutex)      | 158.9     | 180.9     | 216.5     | 185.4    | 1×              |
| `sloppy_counter`       | 90.7      | 92.5      | 92.1      | 91.8     | ~2×             |
| `atomic_sloppy_counter`| 22.5      | 21.4      | 23.3      | 22.4     | ~8.3×           |

All three produce a correct final count of **4,000,000**.

---

## Implementation Analysis

### 1. `counter.cpp` — Global Mutex Counter

Every increment acquires a single `std::mutex`. With two threads hammering the same lock, one thread is almost always blocked waiting for the other to release it. This is pure lock contention: 4 million mutex lock/unlock round-trips, each of which requires an OS-level memory fence and potential thread context switch.

**Why it's slow:** The global mutex becomes a serialization bottleneck. The two threads can never make progress simultaneously — the faster the CPU, the worse the contention ratio.

---

### 2. `sloppy_counter.cpp` — Sloppy Counter with Mutex

Each thread has its own **local counter** and a matching **local mutex**. It increments only the local value under the cheap local lock. When the local value reaches a threshold (100), it acquires the **global lock** and flushes the local total to the global counter, resetting to zero.

With a threshold of 100, the global lock is acquired only once every 100 increments — a **100× reduction in global contention** compared to the naive mutex counter. The local locks are barely contested since each is owned by exactly one thread.

`getSloppyCount()` returns the global value only (may lag by up to `threshold × THREADS`). `getExactCount()` acquires all locks and sums everything for a precise reading.

**Why it's faster:** Global lock contention is slashed by the threshold factor. Local increments are cheap. The `alignas(64)` on the local `Value` struct prevents false sharing between per-thread cache lines.

---

### 3. `atomic_sloppy_counter.cpp` — Sloppy Counter with Atomics

The same sloppy design as above, but the mutexes are replaced entirely with `std::atomic<int>`. Local increments use `fetch_add(1)` (a single hardware atomic instruction, e.g. `LOCK XADD`). The flush to the global counter uses `exchange(0)` on the local slot and `fetch_add` on the global — all lock-free.

There is **no mutex anywhere**, so no OS involvement, no thread sleep/wake overhead, and no kernel-space transitions. Everything stays in user space and maps to a handful of CPU instructions.

**Why it's the fastest:** Atomics avoid OS locking entirely. Hardware-level atomic operations are an order of magnitude cheaper than `std::mutex` acquire/release. Combined with the sloppy batching that reduces global atomic contention, this is the best of both worlds.
