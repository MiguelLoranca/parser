#include "utils/arena.h"

#include <stdlib.h>
#include <string.h>

/* One chunk of arena memory, allocated with a single malloc.
 *   next  next block in the chain (NULL for the last)
 *   cap   usable bytes in data[]
 *   used  bytes consumed so far, including alignment padding
 *   data  the payload (flexible array member) */
struct ArenaBlock {
    ArenaBlock *next;
    size_t cap;
    size_t used;
    unsigned char data[];
};

/* Try to carve `size` bytes aligned to `align` out of block `b`.
 * Alignment is applied to the real address, not the offset. Returns NULL
 * if the block does not have enough room. Overflow-safe. */
static void *arena_block_take(ArenaBlock *b, size_t size, size_t align)
{
    uintptr_t base = (uintptr_t)b->data;
    uintptr_t addr = (base + b->used + (align - 1)) & ~(uintptr_t)(align - 1);
    size_t offset = (size_t)(addr - base);

    if (offset > b->cap || size > b->cap - offset) {
        return NULL;
    }
    b->used = offset + size;
    return b->data + offset;
}

/* Strategy: try the current block; if full, advance through blocks kept from
 * an earlier reset/rewind (clearing each as it is reused); only when the
 * chain is exhausted, malloc a new block and append it. */
void *arena_alloc_aligned(Arena *a, size_t size, size_t align)
{
    if (align == 0 || (align & (align - 1)) != 0) {
        return NULL;
    }

    while (a->current) {
        void *p = arena_block_take(a->current, size, align);
        if (p) {
            return p;
        }
        if (!a->current->next) {
            break;
        }
        a->current = a->current->next;
        a->current->used = 0;
    }

    if (size > SIZE_MAX - sizeof(ArenaBlock) - (align - 1)) {
        return NULL;
    }
    size_t need = size + (align - 1);
    size_t cap = a->block_size ? a->block_size : ARENA_DEFAULT_BLOCK;
    if (cap < need) {
        cap = need;
    }
    if (cap > SIZE_MAX - sizeof(ArenaBlock)) {
        return NULL;
    }

    ArenaBlock *b = malloc(sizeof(*b) + cap);
    if (!b) {
        return NULL;
    }
    b->next = NULL;
    b->cap = cap;
    b->used = 0;

    if (a->current) {
        a->current->next = b;
    } else {
        a->head = b;
    }
    a->current = b;

    return arena_block_take(b, size, align);
}

void *arena_alloc(Arena *a, size_t size)
{
    return arena_alloc_aligned(a, size, alignof(max_align_t));
}

void *arena_calloc(Arena *a, size_t count, size_t size)
{
    if (size != 0 && count > SIZE_MAX / size) {
        return NULL;
    }
    void *p = arena_alloc(a, count * size);
    if (p) {
        memset(p, 0, count * size);
    }
    return p;
}

char *arena_strdup(Arena *a, const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = arena_alloc_aligned(a, n, 1);
    if (p) {
        memcpy(p, s, n);
    }
    return p;
}

ArenaMark arena_mark(const Arena *a)
{
    ArenaMark m = { a->current, a->current ? a->current->used : 0 };
    return m;
}

void arena_rewind(Arena *a, ArenaMark m)
{
    if (!m.block) {
        arena_reset(a);
        return;
    }
    a->current = m.block;
    a->current->used = m.used;
}

void arena_reset(Arena *a)
{
    a->current = a->head;
    if (a->current) {
        a->current->used = 0;
    }
}

void arena_free(Arena *a)
{
    ArenaBlock *b = a->head;
    while (b) {
        ArenaBlock *next = b->next;
        free(b);
        b = next;
    }
    a->head = NULL;
    a->current = NULL;
}
