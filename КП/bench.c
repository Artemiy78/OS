
#include <stdint.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include "allocator.h"

#define ARENA  (64UL << 20)   
#define N      50000          
#define ROUNDS 5               

typedef struct {
    const char *name;
    Allocator *(*create)(void *, size_t);
    void *(*alloc)(Allocator *, size_t);
    void (*release)(Allocator *, void *);
} Impl;

static Impl impls[] = {
    {"mk",    mk_create,    mk_alloc,    mk_free},
    {"buddy", buddy_create, buddy_alloc, buddy_free},
};

static size_t sizes[N];
static void *ptrs[N];
static uint64_t seed;

static void print_str(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    if (write(1, s, n) < 0) return;
}

static void print_u64(uint64_t v) {
    char buf[21];
    int i = 20;
    buf[i] = 0;
    if (v == 0) buf[--i] = '0';
    while (v) { buf[--i] = '0' + v % 10; v /= 10; }
    print_str(buf + i);
}

static void print_ratio(uint64_t num, uint64_t den) { 
    uint64_t x = num * 1000 / den;
    print_u64(x / 1000);
    print_str(".");
    if (x % 1000 < 100) print_str("0");
    if (x % 1000 < 10) print_str("0");
    print_u64(x % 1000);
}

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

static size_t rnd_size(void) {                      
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return 16 + (seed >> 33) % 497;
}

static int check(Impl *im, void *mem) {
    Allocator *a = im->create(mem, ARENA);
    seed = 1;
    for (int i = 0; i < 2000; i++) {
        sizes[i] = rnd_size();
        ptrs[i] = im->alloc(a, sizes[i]);
        if (!ptrs[i]) return 0;
        for (size_t j = 0; j < sizes[i]; j++) ((unsigned char *)ptrs[i])[j] = i & 0xFF;
    }
    for (int i = 0; i < 2000; i++)
        for (size_t j = 0; j < sizes[i]; j++)
            if (((unsigned char *)ptrs[i])[j] != (i & 0xFF)) return 0;
    for (int i = 0; i < 2000; i++) im->release(a, ptrs[i]);
    return im->alloc(a, 100) != NULL; 
}

static void speed(Impl *im, void *mem) {
    uint64_t best_a = ~0ULL, best_f = ~0ULL;
    for (int r = 0; r < ROUNDS; r++) {
        Allocator *a = im->create(mem, ARENA);
        uint64_t t0 = now_ns();
        for (int i = 0; i < N; i++) ptrs[i] = im->alloc(a, sizes[i]);
        uint64_t t1 = now_ns();
        for (int i = 0; i < N; i++) im->release(a, ptrs[i]);
        uint64_t t2 = now_ns();
        if (t1 - t0 < best_a) best_a = t1 - t0;
        if (t2 - t1 < best_f) best_f = t2 - t1;
    }
    print_str("  alloc: "); print_ratio(best_a, N); print_str(" ns/op\n");
    print_str("  free:  "); print_ratio(best_f, N); print_str(" ns/op\n");
}

static void utilization(Impl *im, void *mem) {
    Allocator *a = im->create(mem, ARENA);
    uint64_t useful = 0;
    seed = 777;
    for (;;) {
        size_t s = rnd_size();
        if (!im->alloc(a, s)) break;
        useful += s;
    }
    print_str("  utilization: "); print_ratio(useful, ARENA); print_str("\n");
}

int main(void) {
    void *mem = mmap(NULL, ARENA, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) return 1;

    seed = 42;
    for (int i = 0; i < N; i++) sizes[i] = rnd_size();

    for (int k = 0; k < 2; k++) {
        print_str(impls[k].name);
        print_str(check(&impls[k], mem) ? ": correctness OK\n" : ": correctness FAIL\n");
        speed(&impls[k], mem);
        utilization(&impls[k], mem);
    }
    munmap(mem, ARENA);
    return 0;
}

