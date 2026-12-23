# Module 01 • Examiner’s key
Score against the units in the exam. Accept equivalent reasoning and machine-specific evidence.

## A · 3 each

1. ISA defines visible instructions and registers (x86-64 ADD). Microarchitecture implements them (pipeline depth or execution ports). ABI defines binary interfaces (first integer argument in RDI under System V AMD64).
2. Fetch instruction bytes, decode operations and operands, compute the address and load data, then add with the ALU. The add needs the loaded value, a read-after-write dependency. Independent instructions can execute while waiting.
3. A conditional jump tests flags and selects target or fall-through. Prediction chooses a likely next instruction address before resolution. On a miss the CPU discards wrong-path architectural results and redirects fetch. Cache effects may remain.
4. Eight logical CPUs. Siblings share execution resources and typically L1. If four workers already saturate memory bandwidth, more may add contention or scheduling overhead. Twenty runnable threads do not imply twenty simultaneously executing threads.
5. Virtual space describes mappings. Resident pages occupy physical RAM. A first write can fault to obtain a private zero-filled page. This needs no file read. Allocator metadata and OS policies can affect actual residency.
6. Registers hold operands directly. Hardware caches retain lines. DRAM backs resident pages. A buffered file read may populate the OS page cache from SSD if absent. An L1 miss can hit L2, L3, another core’s cache or DRAM. Storage I/O is a separate OS mechanism.
7. Temporal means reusing a lookup table soon. Spatial means consuming neighboring array entries. Scattered nodes waste line space and dependent pointers hinder prefetch and overlap.
8. Different objects in one coherence line can force repeated ownership transfers on writes. A data race involves unsynchronized conflicting accesses to the same memory location, at least one a write, with at least one non-atomic access. Compare separated versus adjacent counters with identical relaxed atomic increments, iterations and placement on distinct physical cores.
9. SIMD uses one instruction across lanes. Cores execute independent streams. SIMT groups GPU threads into warps or wavefronts that issue instructions together. All three can coexist, for example vectorized CPU workers preparing GPU batches.
10. Small jobs can lose to transfer and launch costs. Large products have many independent outputs and substantial arithmetic per byte with tiling. Reusing device buffers amortizes transfers. Measure end to end.

## B · 4 each

1. 11010110 = 128+64+16+4+2 = 214. Signed value 214−256 = −42. Bytes 78 D6 34 12.
2. RAX = 0x000000000000007F because a 32-bit write clears the high half. AL = 0x80. CF=0 (no unsigned carry), OF=1 (+128 exceeds signed byte range). CMP replaces those flags. Equal bytes give ZF=1, so JE is taken.
3. IPC=1.2/0.6=2. CPI=0.5. Time=0.6/3=0.20 s. New time=1.2×0.8/4=0.24 s. Speedup=0.833×, hence 20% more elapsed time.
4. 64/4=16 values per line. 4096/64=64 aligned lines or 65 after shifting. Aligned scan has 64 misses and 960/1024=93.75% hits.
5. Sign bit 1, exponent 128−127=1, significand 1.01₂=1.25, value −2.5. At 2²⁴ the next larger float is two away. The midpoint 16,777,217 rounds to even 16,777,216. An increment can disappear.

## C · Evidence to look for

**C1.** Return 4,294,967,295, stored 1 modulo 2³². RDI points to the object, ESI holds 2, EAX carries the original value. A possible trace is mov eax,[rdi] then add esi,eax then mov [rdi],esi then ret. Extra spills at -O0 are common. Inspect the function symbol because main may inline or fold it. Ordinary C accesses provide no atomic synchronization. Use a mutex or atomic_fetch_add for shared updates.

**C2.** A reference implementation follows. Validate length by division and remainder to avoid overflow.

~~~c
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
bool parse(const uint8_t *buf, size_t n, uint16_t *count) {
    if (!buf || !count || n < 2) return false;
    uint16_t k = (uint16_t)(((uint32_t)buf[0] << 8) | buf[1]);
    size_t payload = n - 2;
    if (payload % 4 || payload / 4 != k) return false;
    *count = k;
    return true;
}
~~~

Test null pointers, n=0 or 1, 00 00 alone (success 0), 00 01 plus four bytes (success 1), three or five bytes (fail), FF FF alone (fail). Start a valid record at offset one in an aligned byte buffer. Initialize output to 77 before each failure and assert it remains 77. A valid maximal packet has 262,142 bytes.

**C3.** Inner strides 4 and 4096 bytes. Sum = 2N × N(N−1)/2 = N²(N−1) = 1,072,693,248. Row order typically exploits adjacent data. Check that the compiler kept both loops. Use min–max or IQR alongside the median. Possible confounders include prefetching, cache-set conflicts, TLB misses, scheduling, frequency changes and vectorization. Pad to 1025 columns while traversing only 1024, or repeat with vectorization disabled. Timing alone cannot identify which cause dominates.

**C4.** 3f800000, 80000000, 3dcccccd. Copy four bytes into uint32_t on this target. Left grouping yields 3, right yields 0 because b+3 rounds back to b. Use isnan(x) from math.h. NaN is unequal to itself under normal IEEE semantics.

**C5.** Use size_t indices and unsigned addition. Compare every element with a scalar expectation, including UINT32_MAX+1u → 0. Check guard values past n. A 16-byte packed add handles four uint32_t lanes, a 32-byte add eight. Look for paddd/vpaddd, scalar cleanup or masked lanes. GCC may choose different widths. Total traffic 3×10⁶×4=12 MB. Transfer 1 ms, total 1.14 ms versus 0.60 ms CPU. Resident case 0.14 ms assuming the fixed charge remains. The boundaries differ if the host needs the result.

## D · 2 each

1. Use buf[0] | ((uint32_t)buf[1] << 8). The second byte now carries bits 8–15.
2. Reading buf[1] before checking n≥2 fails for a one-byte object. Validate the payload before iterating.
3. Accessing different lines can change timing. For sensitive operations prefer vetted implementations with secret-independent access patterns and control flow.
4. Physical row stride becomes 4100 bytes. This may distribute accesses across more cache sets. Keep logical dimensions and work fixed, verify sums and compare repeated timings. A speedup is not guaranteed.
5. Ask for raw repeated runs and source plus build flags/environment. Require equal outputs against an independent reference. Include setup or transfers consistently.
