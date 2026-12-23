# Computer architecture • Linux + C field guide
Linux x86-64 • Bash • GCC • Intel assembly syntax. Run examples on your own programs. Core commands need no sudo. Tool installation, virtual CPU topology and counter access vary on school systems and WSL.

## 01 / Inspect the machine

~~~bash
uname -m                        # ISA exposed to this OS
lscpu                           # model, sockets, SMT, caches
lscpu -e=CPU,CORE,SOCKET,ONLINE # compare (socket,core) pairs
lscpu -C                        # cache geometry if supported
nproc                           # available processing units
taskset -pc $$                  # allowed CPUs of this shell
grep -m1 '^flags' /proc/cpuinfo # advertised x86 features
free -h                         # available memory vs used
getconf PAGESIZE                # bytes per base page
cat /proc/$$/maps               # virtual regions and permissions
grep -E 'Vm(Size|RSS)' /proc/$$/status
pmap -x $$                      # per-region accounting
ps -L -p $$ -o pid,tid,psr,stat,comm
od -Ax -tx1 -N32 /bin/ls        # first 32 bytes in address order
~~~

In a VM, topology describes the guest. Missing sysfs can break lscpu. Cache totals may combine several instances. RSS includes shared resident pages. VmSize includes virtual reservations.

## 02 / Compile, compare and inspect

Use the bundled traversal.c for these commands. For another program substitute its source and function names. Add -pthread for pthreads and -lm after sources for math functions if needed.

~~~bash
gcc --version
gcc -std=c11 -Wall -Wextra -Wpedantic -g3 -O0 traversal.c -o debug
gcc -O2 -S -masm=intel traversal.c -o optimized.s
gcc -O2 -g traversal.c -o fast
file fast
readelf -h -S -l fast           # ELF header, sections, segments
nm -n fast | grep scan          # symbol addresses
objdump -d -Mintel --disassemble=scan fast
size fast                       # text, data, bss totals
gcc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer traversal.c -o check
./check
~~~

ASan catches many bad accesses. UBSan diagnoses selected undefined behavior including signed overflow. Neither proves safety. For a threaded file use a separate build with -fsanitize=thread -g -O1 -pthread when available. Never benchmark instrumented binaries.

## 03 / Debug at instruction level

Run **gdb -q ./debug** and enter the following inside GDB.

~~~gdb
set disassembly-flavor intel
break scan
run
disassemble /r scan
info registers rip rsp rbp rax rdi rsi eflags
x/6i $pc
x/4gx $rsp
x/16xb &a[0][0]
x/4uw &a[0][0]
p/x a[0][1]
display/i $pc
stepi
nexti
bt
finish
continue
quit
~~~

x/16xb = 16 hex bytes. x/4uw = four unsigned 4-byte words. stepi enters calls, nexti steps over them. If debugging is blocked, inspect static disassembly.

**System V AMD64 integer/pointer arguments** RDI, RSI, RDX, RCX, R8, R9. Return an int in EAX, a pointer in RAX. Scalar float arguments normally begin at XMM0. RSP tracks the stack top. RBP may be an ordinary saved register. A write to EAX clears high RAX bits. AL changes only the low byte.

| Intel form | Meaning |
|---|---|
| mov eax,[rdi+rcx*4] | Load a 32-bit array element |
| mov [rdi],eax | Store four bytes |
| lea rax,[rdi+rcx*4] | Compute address without reading memory |
| movzx / movsx | Zero / sign extension |
| cmp a,b / test a,b | Set flags from subtraction / bitwise AND, discard result |
| je / jne | ZF set / clear |
| jb / ja | Unsigned below / above after cmp |
| jl / jg | Signed less / greater after cmp |
| shr / sar | Logical / arithmetic right shift |
| call / ret | Save return address and branch / pop return address into RIP |

CF indicates unsigned carry on addition or borrow on subtraction. OF indicates signed overflow. SF copies the result sign bit. Fetch → decode → execute is a model. Independent operations can overlap. Mispredictions discard wrong-path work.

## 04 / C patterns worth recoding

~~~c
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdio.h>

bool bit_set(uint32_t x, unsigned k) {
    return k < 32 && (x & (UINT32_C(1) << k)) != 0;
}
// With k < 32 and uint32_t mask = UINT32_C(1) << k
// set x |= mask, clear x &= ~mask, toggle x ^= mask.
uint16_t read_be16(const uint8_t p[static 2]) {
    return (uint16_t)(((uint32_t)p[0] << 8) | p[1]);
}
bool fits(size_t len, size_t offset, size_t need) {
    return offset <= len && need <= len - offset;
}
uint32_t *allocate_words(size_t n) {
    if (!n || n > SIZE_MAX / sizeof(uint32_t)) return NULL;
    return malloc(n * sizeof(uint32_t)); // caller checks and frees
}
void inspect_float(float f) {
    _Static_assert(sizeof(float)==sizeof(uint32_t), "need 32-bit float");
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    printf("bits=%08" PRIx32 " value=%a\n", u, (double)f);
}
bool close_enough(double a, double b, double abs_tol, double rel_tol) {
    if (a == b) return true;
    if (!isfinite(a) || !isfinite(b)) return false;
    return fabs(a-b) <= fmax(abs_tol, rel_tol*fmax(fabs(a),fabs(b)));
}
void add_words(size_t n, const uint32_t *a, const uint32_t *b,
               uint32_t *restrict out) {
    for (size_t i=0; i<n; ++i) out[i]=a[i]+b[i];
}
~~~

Use finite nonnegative tolerances chosen for the problem, typically rel_tol below 1. Validate available bytes before read_be16. Avoid incompatible pointer casts and misaligned loads. Respect restrict by keeping output disjoint. For exact IDs and counts use integers. In network code use htons/ntohs or htonl/ntohl on complete 16/32-bit values, without double-converting manually decoded bytes.

## 05 / Measure and vectorize

~~~bash
gcc -O2 -fno-tree-vectorize -fno-loop-interchange traversal.c -o scalar
./scalar > local.csv
gcc -O3 -march=native -fopt-info-vec-all=vec.log traversal.c -o native
head -40 vec.log
objdump -d -Mintel --disassemble=scan native
# Optional, only where supported
perf stat -r 5 -e cycles,instructions,branches,branch-misses,cache-misses ./scalar
command -v nvidia-smi && nvidia-smi
~~~

Use taskset -c 2 ./scalar only if CPU 2 is allowed. Native binaries may require features absent elsewhere. A vectorized loop can still be memory-bound. Generic cache-misses does not give separate L1/L2/L3 counts. perf here measures the entire process. If unavailable use the monotonic timer in traversal.c and report elapsed time only. GPU work is often asynchronous. Synchronize before stopping a host timer and separate transfers from kernel time.

~~~bash
python3 - <<'PY'
import csv, statistics
with open('local.csv') as f:
    rows = list(csv.DictReader(f))
for order in ('row', 'column'):
    v = [int(r['ns'])/1e6 for r in rows if r['order']==order]
    print(order, 'min/median/max ms', min(v), statistics.median(v), max(v))
PY
~~~

## 06 / Mental arithmetic

| Quantity | Rule |
|---|---|
| Binary and hex | 4 bits per hex digit. 1 KiB = 1024 B. 1 MB = 10⁶ B |
| Unsigned w bits | 0 … 2ʷ−1. Unsigned arithmetic at width w wraps modulo 2ʷ |
| Two’s complement | −2ʷ⁻¹ … 2ʷ⁻¹−1. If high bit set, subtract 2ʷ from raw unsigned value |
| C traps | Small types often promote to int. Signed overflow is undefined. Shift counts must be below promoted width and nonnegative |
| Binary32 / binary64 | Sign, exponent, stored fraction = 1/8/23 or 1/11/52. Bias 127 or 1023 |
| Normal float | (−1)ˢ × (1 + fraction/2ᵖ) × 2^(E−bias), p stored fraction bits |
| Exceptional exponents | E=0 uses leading 0 and exponent 1−bias for subnormals or signed zero. All ones gives infinity if fraction zero, otherwise NaN |
| Execution | IPC = instructions/cycles. Time = instructions × CPI / Hz at constant clock |
| Cache | Line number = address / line bytes rounded down. Offset = address modulo line bytes |
| Hierarchy | Registers → L1 → L2 → shared last-level cache on typical desktops → DRAM. Storage requires OS I/O |
| Cost | One-level average access = hit time + miss rate × extra miss penalty |
| SIMD | Lanes = vector bits / element bits. Handle leftovers safely |
| Tensor | (M×K) times (K×N) gives M×N, about 2MKN floating operations |
| GPU | Sequential total = launch + transfers + kernel. Transfer time = bytes / bandwidth |
| Timing | Speedup = baseline time / candidate time. Logical GB/s = useful bytes / elapsed ns |

For threaded counters distinguish coherence from synchronization. Padding may reduce false sharing. Only correct synchronization fixes races. For sensitive data avoid secret-dependent table access and use reviewed libraries.
