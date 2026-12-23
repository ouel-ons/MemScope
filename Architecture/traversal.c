#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
enum { N=2048, RUNS=11 };
static uint32_t a[N][N];
static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) { perror("clock"); exit(1); }
    return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;
}
__attribute__((noinline,noipa))
static uint64_t scan(int column) {
    uint64_t sum=0;
    if (column) {
        for(int j=0;j<N;j++)
            for(int i=0;i<N;i++) sum+=a[i][j];
    } else {
        for(int i=0;i<N;i++)
            for(int j=0;j<N;j++) sum+=a[i][j];
    }
    return sum;
}
int main(void) {
    uint64_t expected=0;
    for(int i=0;i<N;i++) for(int j=0;j<N;j++)
        expected+=(a[i][j]=(uint32_t)((i*17+j)%251));
    puts("round,order,ns,checksum");
    for(int r=0;r<=RUNS;r++) for(int k=0;k<2;k++) {
        int column=(r+k)%2;
        uint64_t start=ns(), s=scan(column), elapsed=ns()-start;
        if(s!=expected) return 1;
        if(r) printf("%d,%s,%"PRIu64",%"PRIu64"\n",r,column?"column":"row",elapsed,s);
    }
}
