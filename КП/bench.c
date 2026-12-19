#include <sys/mman.h>
#include <time.h>
#include "io.h"
#include "allocator.h"

#define ARENA (64 * 1024 * 1024)
#define N 50000
#define ROUNDS 5

typedef struct
{
    const char *name;
    Allocator *(*create)(void *, size_t);
    void *(*alloc)(Allocator *, size_t);
    void (*release)(Allocator *, void *);
} Impl;

static Impl impls[] = {
    {"mk", mk_create, mk_alloc, mk_free},
    {"buddy", buddy_create, buddy_alloc, buddy_free},
};

static size_t sizes[N];
static void *ptrs[N];

static long long now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int check(Impl *im, void *mem)
{
    size_t s[1000];
    char *p[1000];
    Allocator *a = im->create(mem, ARENA);
    srand(1);

    for (int i = 0; i < 1000; i++)
    {
        s[i] = 16 + rand() % 497;
        p[i] = im->alloc(a, s[i]);
        if (p[i] == NULL)
            return 0;
        for (size_t j = 0; j < s[i]; j++)
            p[i][j] = i % 100;
    }
    for (int i = 0; i < 1000; i++)
        for (size_t j = 0; j < s[i]; j++)
            if (p[i][j] != i % 100)
                return 0;

    for (int i = 0; i < 1000; i++)
        im->release(a, p[i]);
    return im->alloc(a, 100) != NULL;
}

static void speed(Impl *im, void *mem)
{
    long long best_alloc = 1000000000000000LL;
    long long best_free = 1000000000000000LL;

    for (int r = 0; r < ROUNDS; r++)
    {
        Allocator *a = im->create(mem, ARENA);

        long long t0 = now_ns();
        for (int i = 0; i < N; i++)
            ptrs[i] = im->alloc(a, sizes[i]);
        long long t1 = now_ns();
        for (int i = 0; i < N; i++)
            im->release(a, ptrs[i]);
        long long t2 = now_ns();

        if (t1 - t0 < best_alloc)
            best_alloc = t1 - t0;
        if (t2 - t1 < best_free)
            best_free = t2 - t1;
    }
    print_str("  alloc: ");
    print_float((double)best_alloc / N);
    print_str(" ns/op\n  free:  ");
    print_float((double)best_free / N);
    print_str(" ns/op\n");
}

static void utilization(Impl *im, void *mem)
{
    Allocator *a = im->create(mem, ARENA);
    long long useful = 0;
    srand(777);

    for (;;)
    {
        size_t s = 16 + rand() % 497;
        if (im->alloc(a, s) == NULL)
            break;
        useful += s;
    }
    print_str("  utilization: ");
    print_float((double)useful / ARENA);
    print_str("\n");
}

int main(void)
{
    void *mem = mmap(NULL, ARENA, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED)
        return 1;

    srand(42);
    for (int i = 0; i < N; i++)
        sizes[i] = 16 + rand() % 497;

    for (int k = 0; k < 2; k++)
    {
        print_str(impls[k].name);
        print_str(check(&impls[k], mem) ? ": correctness OK\n" : ": correctness FAIL\n");
        speed(&impls[k], mem);
        utilization(&impls[k], mem);
    }
    munmap(mem, ARENA);
    return 0;
}