#ifndef ALLOC_H
#define ALLOC_H

/**
 * @file alloc.h
 * @brief Allocation wrappers that terminate the program on failure.
 *
 * These functions behave like malloc(), calloc() and realloc(), except that
 * they never return NULL because memory ran out: they print a message to
 * stderr and call exit(EXIT_FAILURE) instead. Callers therefore do not need
 * to check the result for allocation failures.
 *
 * @note Internal header, not part of the public API.
 */

#include <stddef.h>

/**
 * @brief Allocates a block of memory, terminating the program on failure.
 *
 * @param size Number of bytes to allocate.
 *
 * @return Pointer to the allocated block. The caller must release it with
 *         free(). The contents of the block are uninitialized.
 */
void *xmalloc(const size_t size);

/**
 * @brief Allocates a zero-initialized array, terminating the program on
 *        failure.
 *
 * @param nmemb Number of elements to allocate.
 * @param size  Size of each element in bytes.
 *
 * @return Pointer to the allocated block, with every byte set to zero. The
 *         caller must release it with free().
 */
void *xcalloc(const size_t nmemb, const size_t size);

/**
 * @brief Resizes a block of memory, terminating the program on failure.
 *
 * The contents of the block are preserved up to the smaller of the old and
 * new sizes. The block may move, so the old pointer must not be used after
 * the call.
 *
 * @note A @p size of zero frees @p src and returns NULL. This is the only
 *       case in which NULL is returned.
 *
 * @param src  Block to resize, or NULL to allocate a new one.
 * @param size New size of the block in bytes.
 *
 * @return Pointer to the resized block, or NULL if @p size is zero.
 */
void *xrealloc(void *src, const size_t size);

#endif /* ALLOC_H*/
