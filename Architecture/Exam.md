# Computer architecture • Module 01
**100 points · 3 hours written and practical + 10 minutes oral**

Target Linux x86-64, System V ABI, Intel assembly syntax, C11, 8-bit bytes, 32-bit int, IEEE binary32 with round-to-nearest ties-to-even. Assume 64-byte cache lines for calculations. Use your own programs and synthetic inputs. No GPU, root privileges or performance counters required.

Take A and B closed book. For C use compiler diagnostics, local manuals and your debugger. Keep the answer key, blog, reference and example source closed. Submit answers.md, source, build commands, tests, raw timings and a short interpretation. Mark predictions before running. Explain any missing tooling.

## A · Oral-style theory on paper / 30 points · 35 min

Each question earns one point per requested element.

1. Distinguish ISA, microarchitecture and ABI. Give one example of what each specifies.
2. Trace an integer load followed by a dependent add through fetch, decode and execution. Identify the dependency and explain one way a CPU can hide the wait.
3. Explain how a conditional jump selects the next RIP, what a predictor guesses and what happens to work on the wrong path.
4. On 4 cores with two-way SMT and 20 runnable pthreads, how many logical CPUs exist, which resources are shared, and why could 8 workers lose to 4?
5. A program reserves 256 MiB and touches only a page. Explain virtual vs resident memory, a possible first-write fault and why that fault need not involve disk.
6. Contrast registers, caches and DRAM. Where does a file on SSD fit when a process first reads it? Explain why an L1 miss does not imply disk I/O.
7. Give one example each of temporal and spatial locality. Explain why a linked list can be slower to scan than an array with the same element count.
8. Two threads increment separate adjacent counters. Explain false sharing, distinguish it from a C data race and propose a controlled comparison.
9. Distinguish CPU SIMD, multicore execution and GPU SIMT. Which can coexist in a single application?
10. Compare a single tiny vector operation with repeated large matrix multiplications on a discrete GPU. Discuss transfer cost, available parallelism and reuse of resident data.

## B · Trace and calculate / 20 points · 25 min

Show intermediate steps. Each numbered item has four scoring units.

1. Write 0xD6 as eight bits, unsigned decimal and signed two’s complement. List 0x1234D678 in increasing address order on x86.
2. Trace the following instructions. Give RAX after the first instruction, AL after the second, CF/OF after the second, and the final branch decision with ZF.

~~~asm
mov eax, 0x7f
add al, 1
cmp al, 0x80
je equal
~~~

3. A run retires 1.2 billion instructions in 600 million cycles at a fixed 3 GHz. Derive IPC, CPI and CPU time. How much faster is the same instruction count at 4 GHz but CPI 0.8? Give the speedup ratio as old time / new time.
4. A cold 64-byte-aligned array of 1,024 uint32_t values is scanned once. Assume no prefetch or evictions. Calculate elements per line, distinct lines, demand misses and hit rate. How many lines would the same array span if its start moved forward four bytes? Count the two line counts together for one point.
5. Decode binary32 0xC0200000 into sign, unbiased exponent, significand and value. For the final point include why rounding 16,777,217 to binary32 matters for counters.

## C · Practical work / 40 points · 120 min

### C1 · Reconstruct a function / 8 points · 20 min

~~~c
uint32_t update(uint32_t *p, uint32_t delta) {
    uint32_t old = *p;
    *p = old + delta;
    return old;
}
~~~

Write a driver using a valid object initialized to UINT32_MAX and delta 2. Predict return and final memory (2). Build at -O0 and -O2, inspect the standalone function and map argument registers, result and memory operations (3). Show a debugger trace or annotate actual disassembly with before/after state (2). Explain why a single memory add instruction alone would not prove C thread safety (1).

### C2 · Parse a record safely / 10 points · 30 min

Implement this function with stdint.h, stddef.h and stdbool.h.

~~~c
bool parse(const uint8_t *buf, size_t n, uint16_t *count);
~~~

Input is a two-byte big-endian count followed by exactly count records of four bytes each. Zero is legal. Reject nulls, truncated input and trailing bytes. Leave output unchanged on failure. Assume non-null inputs point to valid storage of the stated size. No packed casts or allocations. Score bounds and nulls (2), decoding (2), exact length with safe arithmetic (2), output contract (1), tests under sanitizers if available (3). Include an unaligned input, a maximal count header with no payload and a zero count.

### C3 · Explain a performance gap / 10 points · 35 min

Allocate a 1024 × 1024 row-major uint32_t matrix and fill it with i+j. Sum into uint64_t by rows and by columns. Predict byte strides and the faster order (2). Verify both sums independently (2). Time only the scans with a monotonic clock, one warm-up per order and at least seven alternating pairs. Preserve results and report medians plus spread (3). Inspect the optimized inner loops, explain one confounder and propose a control (3). No points depend on which wins.

### C4 · Floating-point evidence / 6 points · 15 min

Using memcpy, print the binary32 bit patterns of 1.0f, -0.0f and 0.1f as hex (2). Compare (a+b)+c and a+(b+c) for float a=1e20f, b=-1e20f, c=3.0f with intermediate float rounding and no fast-math (2). Explain the difference and write a test for NaN (2).

### C5 · SIMD and GPU decisions / 6 points · 20 min

Write a C loop computing out[i] = a[i] + b[i] for disjoint uint32_t arrays. Verify n = 0, 1, 7, 8, 9, 1003 and a wraparound case (2). Use a GCC vectorization report or disassembly to identify vector width and tail handling, or explain a missed optimization (2). Model a GPU with 0.10 ms fixed overhead, 12 GB/s aggregate sequential host transfers, 0.04 ms kernel time, two inputs and one output of one million elements each. Compare with a 0.60 ms CPU run, then reconsider with both inputs and output staying on the GPU (2). Use decimal GB.

## D · Recoding defense / 10 points · 10 min

Record yourself or have a peer choose the order. Two points each for a correct claim and a convincing demonstration or reason.

1. Recode C2 from memory with a little-endian count. Explain every shift.
2. Show exactly where an untrusted length could cause an out-of-bounds read if a check moved.
3. Explain why cache timing can reveal data-dependent access patterns even with correct bounds. Give a defensive design principle.
4. Predict the effect of padding C3 rows by one element. Which hypothesis would you test?
5. A teammate claims “our optimized code is 10× faster” from one run. Name two artifacts you need and one correctness check.

## Interpreting the score

Suggested target 85/100 with at least 32/40 practical. Revisit any unsafe parser, unexplained arithmetic overflow or incorrect benchmark result regardless of total. Retake missed tasks with new inputs after 48 hours. This is a self-assessment, not a professional credential.
