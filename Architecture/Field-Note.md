# Same sum, different stride
*Computer architecture • Field note 01*

Two C loops read the same 4,194,304 integers, perform the same number of additions and return the same result. Both take Θ(N²) time for an N × N matrix. In one x86-64 Linux sandbox run, changing which index advanced first changed median elapsed time by a factor of **16.23**.

![Row and column traversal diagrams with median times of 1.49 and 24.18 milliseconds](Stride.png)

## Follow the address

For a C array declared as uint32_t a[2048][2048], the byte offset of a[i][j] is 4 × (2048i + j). Increment j and the next load is four bytes away. Increment i and it is 8,192 bytes away.

On a machine with 64-byte cache lines, one aligned line holds 16 of these integers. Row traversal consumes neighbors immediately. Column traversal visits 2,047 other rows before returning to the adjacent element in the first row. Whether that line survives depends on cache capacity and how addresses map to cache sets.

The ratio being close to 16 is intriguing. It does **not** establish a one-to-one relationship between integers per line and elapsed time. A power-of-two stride can concentrate accesses in particular cache sets. It can also stress the translation lookaside buffer (TLB), which caches virtual-to-physical address translations.

## Evidence

| Inner index | Step | Minimum | Median | Maximum |
|---|---:|---:|---:|---:|
| j | 4 B | 1.444 ms | 1.490 ms | 1.867 ms |
| i | 8,192 B | 23.288 ms | 24.182 ms | 30.105 ms |

The supplied C program initializes a 16 MiB matrix, checks every sum against 524,277,618 and measures elapsed time with CLOCK_MONOTONIC. It warms each variant once, then alternates which goes first over 11 paired rounds. Disassembly confirmed scalar loads and pointer advances of 0x4 and 0x2000. The ratio uses unrounded medians.

## What the rest of the architecture changes

| Layer | Question to ask about this loop |
|---|---|
| Binary representation | Are offsets measured in bytes or elements? Hex 0x2000 is 8,192 bytes. |
| Integers | Can the accumulator represent the largest possible sum? A 64-bit unsigned accumulator covers this matrix even with all elements at UINT32_MAX. |
| Floating point | Would changing order change the answer? Rounding can make a floating-point reduction order-dependent. |
| CPU | Which registers hold the pointer, loaded value and running sum? Inspect the generated assembly. |
| Instruction cycle | Can the core overlap independent loads while a previous one waits? Fetch, decode and execution can overlap. |
| RAM | Which pages are resident? Initialization touches the matrix before timing. |
| Caches | How many nearby values get used while the line is still present? |
| Memory hierarchy | Which level serves the request? Timing by itself cannot distinguish L2, L3 and DRAM hits. |
| Cores | Could independent row blocks be summed in parallel? Combine private totals and check bandwidth saturation. |
| SIMD | Can contiguous loads feed several lanes? Widen before accumulating if needed. |
| GPU | Is there enough repeated work to justify transfers? A one-off sum has little computation per byte. |

## Reproduce and challenge the result

Run with GCC on Linux. The source uses GCC-specific attributes to keep the scan visible. The original environment used GCC 14.2.0. The sandbox did not expose reliable CPU topology. Affinity and CPU frequency were uncontrolled. No hardware counters were collected.

~~~bash
gcc -std=c11 -O2 -fno-tree-vectorize -fno-loop-interchange traversal.c -o traversal
./traversal > local.csv
objdump -d -Mintel --disassemble=scan traversal
~~~

Use the median script in the companion cheat sheet. Keep the original runs.csv as a baseline. The first follow-up is to add one unused integer to the end of each row while keeping the logical dimensions fixed. The new stride is 8,196 bytes. A large timing change would motivate a closer look at address mapping. A second follow-up is to repeat across dimensions and machines.

*Provenance: This pilot was generated and run with ChatGPT in a hosted Linux environment. The accompanying source and all 22 measured samples are included for independent replication.*
