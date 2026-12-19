#include "allocator.h"

#define PAGE 4096
#define MIN_SHIFT 4
#define CLASSES 8

typedef struct Node
{
    struct Node *next;
} Node;

struct Allocator
{
    char *base;
    size_t pages;
    size_t hint;
    unsigned *info;
    Node *list[CLASSES];
};

static long find_pages(Allocator *a, size_t n)
{
    size_t run = 0;
    for (size_t i = a->hint; i < a->pages; i++)
    {
        run = a->info[i] ? 0 : run + 1;
        if (run == n)
        {
            size_t start = i - n + 1;
            if (start == a->hint)
                a->hint = i + 1;
            return (long)start;
        }
    }
    return -1;
}

Allocator *mk_create(void *mem, size_t size)
{
    Allocator *a = mem;
    size_t total = size / PAGE;
    size_t meta = (sizeof(*a) + total * sizeof(unsigned) + PAGE - 1) / PAGE;
    if (total <= meta)
        return NULL;
    a->info = (unsigned *)(a + 1);
    a->base = (char *)mem + meta * PAGE;
    a->pages = total - meta;
    a->hint = 0;
    for (size_t i = 0; i < a->pages; i++)
        a->info[i] = 0;
    for (int c = 0; c < CLASSES; c++)
        a->list[c] = NULL;
    return a;
}

void *mk_alloc(Allocator *a, size_t size)
{
    if (size == 0)
        size = 1;

    if (size > PAGE / 2)
    {
        size_t n = (size + PAGE - 1) / PAGE;
        long p = find_pages(a, n);
        if (p < 0)
            return NULL;
        a->info[p] = n * PAGE;
        for (size_t i = 1; i < n; i++)
            a->info[p + i] = 1;
        return a->base + (size_t)p * PAGE;
    }

    int c = 0;
    size_t bs = 1 << MIN_SHIFT;
    while (bs < size)
    {
        bs <<= 1;
        c++;
    }

    if (!a->list[c])
    {
        long p = find_pages(a, 1);
        if (p < 0)
            return NULL;
        a->info[p] = bs;
        char *page = a->base + (size_t)p * PAGE;
        for (size_t off = 0; off + bs <= PAGE; off += bs)
        {
            Node *n = (Node *)(page + off);
            n->next = a->list[c];
            a->list[c] = n;
        }
    }
    Node *n = a->list[c];
    a->list[c] = n->next;
    return n;
}

void mk_free(Allocator *a, void *p)
{
    if (!p)
        return;
    size_t page = ((char *)p - a->base) / PAGE;
    unsigned s = a->info[page];
    if (s > PAGE / 2)
    {
        for (size_t i = 0; i < s / PAGE; i++)
            a->info[page + i] = 0;
        if (page < a->hint)
            a->hint = page;
    }
    else
    {
        int c = __builtin_ctz(s) - MIN_SHIFT;
        Node *n = p;
        n->next = a->list[c];
        a->list[c] = n;
    }
}
