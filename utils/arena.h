/* arena.h - growable arena allocator (C11)
 *
 * An arena hands out memory from large blocks and frees everything at once,
 * instead of tracking each allocation individually. Allocation is a pointer
 * bump; there is no per-object free. When a block fills up, a new one is
 * linked in, so pointers returned earlier stay valid (memory never moves).
 *
 * Usage:
 *   - Zero-initialize:        Arena a = {0};
 *   - Optionally set a.block_size before the first allocation.
 *   - Release everything with arena_free() (or reuse with arena_reset()).
 *
 * Choosing an allocation function:
 *   - Type known:     use arena_new() or arena_array(). They compute the
 *                     size, use alignof(T), and return a typed pointer.
 *   - Type not known: use arena_alloc(), e.g. for untyped byte buffers or
 *                     generic containers where the element type is erased.
 *                     It aligns for any type (alignof(max_align_t)).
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
 * dedicated block big enough to hold it. */
#ifndef ARENA_DEFAULT_BLOCK
#define ARENA_DEFAULT_BLOCK ((size_t)64 * 1024)
#endif

/* Opaque block of arena memory; the layout lives in arena.c. */
typedef struct ArenaBlock ArenaBlock;

/*   head       first block in the chain (NULL until the first allocation)
 *   current    block allocations are currently served from
 *   block_size capacity in bytes of each new block; 0 means
 *              ARENA_DEFAULT_BLOCK. */
typedef struct {
    ArenaBlock *head;
    ArenaBlock *current;
    size_t block_size;
} Arena;

/* A saved position in an arena. Treat the fields as opaque. */
typedef struct {
    ArenaBlock *block;
    size_t used;
} ArenaMark;

/* Allocate `size` bytes whose address is a multiple of `align`
 * (nonzero power of two). Returns uninitialized memory, or NULL on failure. */
void *arena_alloc_aligned(Arena *a, size_t size, size_t align);

/* Allocate `size` bytes aligned for any standard type. */
void *arena_alloc(Arena *a, size_t size);

/* Allocate `count * size` zero-filled bytes. NULL on failure/overflow. */
void *arena_calloc(Arena *a, size_t count, size_t size);

/* Copy the NUL-terminated string `s` into the arena. `s` must not be NULL. */
char *arena_strdup(Arena *a, const char *s);

/* Save the current position so it can be restored with arena_rewind(). */
ArenaMark arena_mark(const Arena *a);

/* Discard everything allocated after the mark; blocks are kept for reuse. */
void arena_rewind(Arena *a, ArenaMark m);

/* Discard every allocation but keep the blocks for reuse. */
void arena_reset(Arena *a);

/* Return all of the arena's memory to the system. Safe on a zeroed arena;
 * the arena may be reused afterwards (block_size is preserved). */
void arena_free(Arena *a);

/* arena_new(a, T) -> T *   (one object, uninitialized) */
#define arena_new(a, T) ((T *)arena_alloc_aligned((a), sizeof(T), alignof(T)))

/* arena_array(a, T, n) -> T *   (n objects, uninitialized)
 * Caveat: `n` is evaluated twice, so avoid side effects (e.g. i++). */
#define arena_array(a, T, n)                                                   \
    ((size_t)(n) > SIZE_MAX / sizeof(T) ?                                      \
         NULL :                                                                \
         (T *)arena_alloc_aligned((a), (size_t)(n) * sizeof(T), alignof(T)))

#endif /* GENCCONTAINERS_ARENA_H */ endif
