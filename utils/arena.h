/* arena.h - growable arena allocator (single header, C11)
 *
 * An arena hands out memory from large blocks and frees everything at once,
 * instead of tracking each allocation individually. Allocation is a pointer
 * bump; there is no per-object free. When a block fills up, a new one is
 * linked in, so pointers returned earlier stay valid (memory never moves).
 *
 * Usage:
 *   - In exactly ONE .c file: #define ARENA_IMPLEMENTATION before including.
 *   - Zero-initialize:        Arena a = {0};
 *   - Optionally set a.block_size before the first allocation.
 *   - Release everything with arena_free() (or reuse with arena_reset()).
 *
 * Choosing an allocation function:
 *   - Type known:     use arena_new() or arena_array(). They compute the
 *                     size, use alignof(T), and return a typed pointer.
 *   - Type not known: use arena_alloc(), e.g. for untyped byte buffers or
 *                     generic containers where the element type is erased.
 *                     It aligns for any type (alignof(max_align_t)), which
 *                     is safe but can waste padding on small allocations.
 *   - Raw bytes or strings, where you want no padding between allocations:
 *                     call arena_alloc_aligned(a, n, 1) directly. This is
 *                     what arena_strdup() does.
 *
 * Notes:
 *   - Returned memory is NOT zeroed unless you use arena_calloc().
 *   - Not thread-safe: use one arena per thread, or lock externally.
 *   - All allocation functions return NULL on failure (out of memory,
 *     size overflow, or invalid alignment).
 */
#ifndef GENCCONTAINERS_ARENA_H
#define GENCCONTAINERS_ARENA_H

#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>

/* Default capacity, in bytes, of each block when Arena.block_size is 0.
 * A single allocation larger than this still succeeds: the arena makes a
 * dedicated block big enough to hold it. Override before including the
 * header if you want a different default. */
#ifndef ARENA_DEFAULT_BLOCK
#define ARENA_DEFAULT_BLOCK ((size_t)64 * 1024)
#endif

/* Opaque block of arena memory; the layout lives in the implementation. */
typedef struct ArenaBlock ArenaBlock;

/* The arena itself. Zero-initialize it (Arena a = {0};) before first use.
 *
 *   head       first block in the chain (NULL until the first allocation)
 *   current    block allocations are currently served from
 *   block_size capacity in bytes of each new block; 0 means
 *              ARENA_DEFAULT_BLOCK. May be set before the first allocation
 *              (e.g. Arena a = {.block_size = 4096};).
 */
typedef struct {
    ArenaBlock *head;
    ArenaBlock *current;
    size_t block_size;
} Arena;

/* A saved position in an arena, created by arena_mark() and consumed by
 * arena_rewind(). Treat the fields as opaque. */
typedef struct {
    ArenaBlock *block;
    size_t used;
} ArenaMark;

/* Allocate `size` bytes whose address is a multiple of `align`.
 *
 *   a      the arena to allocate from
 *   size   number of bytes; 0 is allowed (returns a valid, unique-enough
 *          pointer that must not be dereferenced)
 *   align  required alignment; must be a nonzero power of two
 *
 * Returns uninitialized memory, or NULL if `align` is invalid, the size
 * computation would overflow, or malloc fails. This is the primitive that
 * every other allocation function is built on. */
void *arena_alloc_aligned(Arena *a, size_t size, size_t align);

/* Allocate `size` bytes aligned for any standard type
 * (alignof(max_align_t)). Returns uninitialized memory, or NULL on failure.
 * Use this when the type is not known: untyped byte buffers, or generic
 * containers where the element type is erased. When the type IS known, use
 * arena_new() or arena_array() instead (tighter packing, typed result). For
 * raw bytes or strings where you want zero padding, call
 * arena_alloc_aligned(a, n, 1) directly. */
void *arena_alloc(Arena *a, size_t size);

/* Allocate `count * size` bytes, zero-filled, aligned like arena_alloc().
 * Returns NULL on failure, including when `count * size` would overflow. */
void *arena_calloc(Arena *a, size_t count, size_t size);

/* Copy the NUL-terminated string `s` (including the terminator) into the
 * arena and return the copy, or NULL on failure. The copy lives until the
 * arena is rewound, reset, or freed. `s` must not be NULL. */
char *arena_strdup(Arena *a, const char *s);

/* Record the arena's current position so it can be restored later with
 * arena_rewind(). Cheap (no allocation). Marks are only valid for the arena
 * they came from, and only until that arena is rewound to an earlier mark,
 * reset, or freed. */
ArenaMark arena_mark(const Arena *a);

/* Roll the arena back to a position saved by arena_mark(): everything
 * allocated after the mark is discarded and its memory will be reused by
 * later allocations. Pointers obtained after the mark become invalid. The
 * blocks themselves are kept, not freed. A mark taken from an empty arena
 * behaves like arena_reset(). */
void arena_rewind(Arena *a, ArenaMark m);

/* Discard every allocation but keep the blocks for reuse, so the next round
 * of allocations needs no malloc calls. All previously returned pointers
 * become invalid. Ideal for per-frame or per-request scratch memory. */
void arena_reset(Arena *a);

/* Return all of the arena's memory to the system. All previously returned
 * pointers become invalid. The Arena is left empty and may be reused
 * (block_size is preserved). Safe to call on a zero-initialized arena. */
void arena_free(Arena *a);

/* arena_new(a, T) -> T *
 *
 * Allocate space for one object of type T, correctly sized and aligned.
 * Memory is uninitialized. Returns NULL on failure.
 *
 *   Point *p = arena_new(&a, Point);
 */
#define arena_new(a, T) ((T *)arena_alloc_aligned((a), sizeof(T), alignof(T)))

/* arena_array(a, T, n) -> T *
 *
 * Allocate space for `n` contiguous objects of type T, correctly sized and
 * aligned. Memory is uninitialized. Returns NULL on failure, including when
 * n * sizeof(T) would overflow size_t.
 *
 *   int *nums = arena_array(&a, int, 100);
 *
 * Caveat: the argument `n` is evaluated twice, so do not pass an expression
 * with side effects (e.g. i++). */
#define arena_array(a, T, n)                                                   \
    ((size_t)(n) > SIZE_MAX / sizeof(T) ?                                      \
         NULL :                                                                \
         (T *)arena_alloc_aligned((a), (size_t)(n) * sizeof(T), alignof(T)))

#endif /* ARENA_H */

#ifdef ARENA_IMPLEMENTATION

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
 * Alignment is applied to the real address (not the offset), so it is
 * correct regardless of where malloc placed the block. Returns NULL if the
 * block does not have enough room. Overflow-safe. */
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
 * chain is exhausted, malloc a new block of block_size (or larger if this
 * single request needs it) and append it. */
void *arena_alloc_aligned(Arena *a, size_t size, size_t align)
{
    if (align == 0 || (align & (align - 1)) != 0) {
        return NULL;
    }

    /* try the current block, then any blocks left over from a reset/rewind */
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

#endif
