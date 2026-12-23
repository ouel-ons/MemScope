# MemScope • Can you predict the faster loop?
A small Linux C11 benchmark suite for measuring how data layout, shared cache lines and compiler vectorization affect real programs. Build it incrementally and publish reproducible evidence.

**Research question** — When the useful work stays constant, which changes in access pattern or execution strategy change time per element? The bundled matrix experiment is a pilot. Reimplement the harness yourself before comparing it with the pilot.

## v1 scope

| Experiment | Vary | Hold fixed | Evidence |
|---|---|---|---|
| Matrix traversal | Row, column, padded column | Logical N×N and sum | ns/element vs N, physical stride |
| False sharing | Adjacent vs separated atomic counters | Thread count, relaxed increments, work per worker | ns/increment and verified counts |
| SIMD | Same unsigned array-add loop compiled scalar vs auto-vectorized | Data, target ISA, flags except vectorization | ns/element, vector report, disassembly |

Use Linux or WSL, GCC, Make, pthreads and Python standard library for reports. No privileged commands, external Python packages or GPU required. Optional perf counters may strengthen an explanation. Defer GPU experiments until hardware is available.

## Proposed interface

~~~bash
make test
make bench
./memscope matrix --size 1024 --rounds 11 --csv matrix.csv
./memscope sharing --threads 2 --iterations 1000000 --rounds 11 --csv sharing.csv
./memscope simd --size 1000003 --rounds 11 --csv simd.csv
python3 scripts/report.py matrix.csv
~~~

## Build together in five commits

1. **Timer and correctness first.** Create Makefile, include/memscope.h, src/main.c, src/timer.c, src/matrix.c and tests/test_matrix.c. Implement a monotonic ns timer and row sum over a flat array with explicit pitch. First test a 2×2 input stored as [1,2,99,3,4,99] with pitch 3. Expected 10, never 208. Validate size multiplication before allocation. Make test must pass before adding timings.
2. **Matrix experiment.** Add column scans and row padding. Test N=1, 3, 17 and non-square fixtures. Fill logical entries with i+j. Check against N²(N−1) using a bounded N from 1 through 4096. Reject malformed, negative, zero and out-of-range CLI values. Check allocation failures. Sweep 64, 256, 512, 1024 and 2048. Inspect assembly for loop interchange.
3. **Coherence experiment.** Use C11 atomic_fetch_add_explicit with memory_order_relaxed. Check lock freedom and actual addresses. Align the base and separate slots by the measured line size. Confirm adjacent slots really share a line. Synchronize worker starts, exclude thread creation, join all workers and verify totals. Report affinity and SMT placement if known. Compare 1 and 2 workers before scaling.
4. **SIMD experiment.** Compile separate translation units at -O3 with the same ISA, disabling tree vectorization in the scalar unit. Keep LTO off. Inspect actual machine code. Compare every output with an independent reference, especially lengths around a vector width. Never assume a speedup.
5. **Publish evidence.** Add scripts/report.py, docs/method.md, results/example.csv, a chart with labeled axes, README and CI. CI checks correctness, CLI failures and CSV shape. Avoid timing thresholds on shared runners. Choose a license before inviting reuse.

## Measurement contract

- Record compiler, flags, OS, exposed CPU, virtualization, affinity, line-size assumption and commit. Redact hostnames and user paths.
- Allocate and initialize outside timing. Warm up each variant. Alternate or randomize order with a recorded seed. Collect ≥11 samples per variant. Batch tiny inputs, consume all results and inspect optimized loops.
- One CSV row per trial with experiment, variant, size, pitch, threads, round, elapsed_ns, operations, checksum. Keep raw values. Report median and IQR, define operation counts and give ratios of medians.
- A null result is publishable. Separate observation from hypothesis. Do not infer exact cache sizes or miss counts from time alone.
- Test warning-clean debug and release builds, ASan/UBSan, and a separate TSan build where supported. Use a bounded memory budget and handle partial thread creation failures.

## Definition of done

A reviewer can clone, run make test, reproduce one figure from raw CSV and explain one surprising outcome in five minutes. Put the most informative plot first in the README. Include a limitations section and a brief comparison between school Linux and WSL if both are available.

**First session** — Design the row_sum(data, rows, cols, pitch) contract. Decide whether pitch is bytes or elements, specify valid bounds, then write the padded fixture before the implementation.
