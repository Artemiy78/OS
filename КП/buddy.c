
#include "allocator.h"

#define MIN_ORDER 5             
#define MAX_ORDER 30
#define HDR       8         

typedef struct Blk {
    unsigned char order, free;  
    struct Blk *next, *prev;  
} Blk;                        

struct Allocator {
    char *base;            
    size_t total;           
    Blk *list[MAX_ORDER + 1];   
};

static void push(Allocator *b, Blk *x, int k) {
    x->order = k;
    x->free = 1;
    x->prev = NULL;
    x->next = b->list[k];
    if (x->next) x->next->prev = x;
    b->list[k] = x;
}

static void detach(Allocator *b, Blk *x) {
    if (x->prev) x->prev->next = x->next;
    else b->list[x->order] = x->next;
    if (x->next) x->next->prev = x->prev;
}

Allocator *buddy_create(void *mem, size_t size) {
    Allocator *b = mem;
    size_t start = (sizeof(*b) + 31) & ~(size_t)31; 
    if (size <= start) return NULL;
    b->base = (char *)mem + start;
    b->total = size - start;
    for (int k = 0; k <= MAX_ORDER; k++) b->list[k] = NULL;

    size_t off = 0;
    for (int k = MAX_ORDER; k >= MIN_ORDER; k--) {
        if (b->total & ((size_t)1 << k)) {
            push(b, (Blk *)(b->base + off), k);
            off += (size_t)1 << k;
        }
    }
    return b;
}

void *buddy_alloc(Allocator *b, size_t size) {
    size += HDR;
    int k = MIN_ORDER;
    while (((size_t)1 << k) < size) {
        if (++k > MAX_ORDER) return NULL;
    }

    int j = k;                             
    while (j <= MAX_ORDER && !b->list[j]) j++;
    if (j > MAX_ORDER) return NULL;

    Blk *blk = b->list[j];
    detach(b, blk);
    while (j > k) {                             
        j--;
        push(b, (Blk *)((char *)blk + ((size_t)1 << j)), j);
    }
    blk->order = k;
    blk->free = 0;
    return (char *)blk + HDR;
}

void buddy_free(Allocator *b, void *p) {
    if (!p) return;
    Blk *blk = (Blk *)((char *)p - HDR);
    int k = blk->order;

    while (k < MAX_ORDER) {                
        size_t off = (char *)blk - b->base;
        size_t boff = off ^ ((size_t)1 << k);
        if (boff + ((size_t)1 << k) > b->total) break;  
        Blk *buddy = (Blk *)(b->base + boff);
        if (!buddy->free || buddy->order != k) break; 
        detach(b, buddy);
        if (boff < off) blk = buddy; 
        k++;
    }
    push(b, blk, k);
}

