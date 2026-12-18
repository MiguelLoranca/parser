#ifndef LEXER_TOKEN_ARR_H
#define LEXER_TOKEN_ARR_H

/**
 * @file token_arr.h
 * @brief Growable array of Token values, used by the Lexer to store its
 *        output.
 *
 * Tokens are stored by value, so the array owns all of its data. Releasing
 * it with token_arr_deinit() is the only cleanup needed.
 *
 * @par Typical usage
 * @code{.c}
 * TokenArr *arr = token_arr_init(16);
 *
 * Token tok;
 * // ... fill in tok ...
 * if (token_arr_append(arr, &tok) != TOKENARR_OK) {
 *     // handle the error
 * }
 *
 * Token copy;
 * if (token_arr_get(arr, 0, &copy) == TOKENARR_OK) {
 *     // copy stays valid even after arr is released
 * }
 *
 * if (token_arr_deinit(&arr) != TOKENARR_OK) {
 *     // arr was already NULL
 * }
 * @endcode
 *
 * @par Error handling
 * Most functions report problems through a TokenArrStatus value, and the
 * functions that return one are marked so that GCC and Clang warn when the
 * result is ignored. Running out of memory is the exception: it terminates
 * the program instead of being reported.
 */

#include "lexer/token.h"

#include <stddef.h>

/**
 * @def LEXER_WARN_UNUSED
 * @brief Makes GCC and Clang warn when the status returned by a function is
 *        ignored. Expands to nothing on other compilers.
 */
#if defined(__GNUC__) || defined(__clang__)
#define LEXER_WARN_UNUSED __attribute__((warn_unused_result))
#else
#define LEXER_WARN_UNUSED
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Result of a TokenArr operation.
 *
 * TOKENARR_OK means success. Every other value is an error.
 */
typedef enum {
    /** The operation completed successfully. */
    TOKENARR_OK,

    /** A required pointer argument was NULL. */
    TOKENARR_WRONG_PTR,

    /**
     * @brief Reserved for a failed initial allocation.
     * @note Not returned at the moment: the allocation wrappers terminate
     *       the program instead.
     */
    TOKENARR_ERR_MALLOC,

    /**
     * @brief Reserved for a failed reallocation while growing.
     * @note Not returned at the moment: the allocation wrappers terminate
     *       the program instead.
     */
    TOKENARR_ERR_REALLOC,

    /** The capacity cannot be doubled without overflowing size_t. */
    TOKENARR_ERR_OVERFLOW,

    /**
     * @brief Reserved for an invalid capacity.
     * @note Not returned at the moment: token_arr_init() reports a capacity
     *       of zero by returning NULL.
     */
    TOKENARR_ERR_INVALID_SIZE,

    /** The given index is not smaller than the length of the array. */
    TOKENARR_IDX_OUT_OF_BOUNDS,
} TokenArrStatus;

/**
 * @brief Dynamic array of Token values that grows automatically.
 *
 * The fields can be read directly, but they must only be changed through the
 * token_arr_* functions, which keep them consistent with each other.
 *
 * @invariant length <= capacity
 */
typedef struct TokenArr {
    /**
     * @brief Heap-allocated buffer with room for @c capacity tokens.
     *
     * Only the first @c length slots hold valid tokens.
     *
     * @warning The buffer may move whenever the array grows. Do not keep
     *          pointers into it across a call to token_arr_append().
     */
    Token *items;

    /** Number of token slots currently allocated. */
    size_t capacity;

    /** Number of token slots currently in use (the valid elements). */
    size_t length;
} TokenArr;

/**
 * @brief Allocates and initializes a new TokenArr.
 *
 * @note On memory exhaustion the program is terminated instead of this
 *       function returning NULL. A NULL return therefore only means that
 *       @p cap was zero.
 *
 * @pre  @p cap is greater than zero.
 * @post On success, the caller owns the returned array and must release it
 *       with token_arr_deinit().
 *
 * @param cap Number of token slots to reserve up front. The array grows on
 *            its own when it fills up.
 *
 * @return A heap-allocated TokenArr with length 0, or NULL if @p cap is
 *         zero.
 *
 * @see token_arr_deinit()
 */
TokenArr *token_arr_init(const size_t cap);

/**
 * @brief Frees a TokenArr and its backing buffer.
 *
 * The pointer is set to NULL after freeing, so a second call on the same
 * variable is rejected instead of freeing the memory twice.
 *
 * @post The pointer referenced by @p token_arr is set to NULL.
 *
 * @warning Every pointer into the array's buffer is invalid after this call.
 *          Tokens copied by value (for example through token_arr_get())
 *          remain valid.
 *
 * @param token_arr Address of the TokenArr pointer to release.
 *
 * @retval TOKENARR_OK        The array was freed.
 * @retval TOKENARR_WRONG_PTR @p token_arr or @p *token_arr is NULL.
 */
TokenArrStatus token_arr_deinit(TokenArr **token_arr) LEXER_WARN_UNUSED;

/**
 * @brief Adds a copy of a Token at the end of the array.
 *
 * When the array is full its capacity is doubled first.
 *
 * @note If memory runs out during that growth, the program is terminated.
 *
 * @warning Growing can move the buffer and invalidate pointers into
 *          @c items.
 *
 * @param token_arr Array to append to.
 * @param item      Token to copy into the array. The array keeps its own
 *                  copy, so the original can be changed or discarded
 *                  afterwards.
 *
 * @retval TOKENARR_OK           The token was appended.
 * @retval TOKENARR_WRONG_PTR    @p token_arr or @p item is NULL.
 * @retval TOKENARR_ERR_OVERFLOW The capacity cannot be doubled without
 *                               overflowing size_t.
 */
TokenArrStatus token_arr_append(TokenArr *token_arr,
                                const Token *item) LEXER_WARN_UNUSED;

/**
 * @brief Exchanges the tokens stored at two positions.
 *
 * Swapping a position with itself is allowed and changes nothing. The array
 * is left unchanged on error.
 *
 * @param token_arr Array to modify.
 * @param index1    Position of the first token.
 * @param index2    Position of the second token.
 *
 * @retval TOKENARR_OK                 The tokens were exchanged.
 * @retval TOKENARR_WRONG_PTR          @p token_arr is NULL.
 * @retval TOKENARR_IDX_OUT_OF_BOUNDS  Either index is >= length.
 */
static inline TokenArrStatus token_arr_swap(TokenArr *token_arr, size_t index1,
                                            size_t index2) LEXER_WARN_UNUSED;

static inline TokenArrStatus token_arr_swap(TokenArr *token_arr, size_t index1,
                                            size_t index2)
{
    if (!token_arr) {
        return TOKENARR_WRONG_PTR;
    }

    if (index1 >= token_arr->length || index2 >= token_arr->length) {
        return TOKENARR_IDX_OUT_OF_BOUNDS;
    }

    Token tmp = token_arr->items[index1];
    token_arr->items[index1] = token_arr->items[index2];
    token_arr->items[index2] = tmp;

    return TOKENARR_OK;
}

/**
 * @brief Removes the token at a position, keeping the order of the rest.
 *
 * Every token after @p idx moves one position down, so the cost grows with
 * the number of tokens that follow. The length decreases by one and the
 * capacity does not change. The array is left unchanged on error.
 *
 * @param token_arr Array to modify.
 * @param idx       Position of the token to remove.
 *
 * @retval TOKENARR_OK                 The token was removed.
 * @retval TOKENARR_WRONG_PTR          @p token_arr is NULL.
 * @retval TOKENARR_IDX_OUT_OF_BOUNDS  @p idx is >= length. This includes any
 *                                     index on an empty array.
 */
TokenArrStatus token_arr_remove(TokenArr *token_arr,
                                const size_t idx) LEXER_WARN_UNUSED;

/**
 * @brief Prints every token of the array to stdout, one per line, followed
 *        by an empty line.
 *
 * Each line is printed with token_println(). Meant for debugging.
 *
 * @param token_arr Array to print.
 *
 * @retval TOKENARR_OK        The array was printed.
 * @retval TOKENARR_WRONG_PTR @p token_arr is NULL.
 *
 * @see token_println()
 */
TokenArrStatus token_arr_println(const TokenArr *token_arr) LEXER_WARN_UNUSED;

/**
 * @brief Copies the token at a position into a caller-provided variable.
 *
 * The copy is independent from the array, so it stays valid even after the
 * array grows or is released. @p buff is left untouched on error.
 *
 * @param token_arr Array to read from.
 * @param index     Position of the token to fetch.
 * @param buff      Where the copy is written. Must not be NULL.
 *
 * @retval TOKENARR_OK                 The token was copied into @p buff.
 * @retval TOKENARR_WRONG_PTR          @p token_arr or @p buff is NULL.
 * @retval TOKENARR_IDX_OUT_OF_BOUNDS  @p index is >= length.
 */
static inline TokenArrStatus token_arr_get(const TokenArr *token_arr,
                                           size_t index,
                                           Token *buff) LEXER_WARN_UNUSED;

static inline TokenArrStatus token_arr_get(const TokenArr *token_arr,
                                           size_t index, Token *buff)
{
    if (!token_arr || !buff) {
        return TOKENARR_WRONG_PTR;
    }

    if (index >= token_arr->length) {
        return TOKENARR_IDX_OUT_OF_BOUNDS;
    }

    *buff = token_arr->items[index];
    return TOKENARR_OK;
}

/**
 * @brief Returns the number of tokens stored in the array.
 *
 * @param ta Array to query. May be NULL.
 *
 * @return Number of valid tokens, or 0 if @p ta is NULL.
 */
static inline size_t token_arr_len(const TokenArr *ta)
{
    if (!ta) {
        return 0;
    }

    return ta->length;
}

static inline const Token *token_arr_at(const TokenArr *token_arr, size_t index)
{
    if (!token_arr || index >= token_arr->length) {
        return NULL;
    }
    return &token_arr->items[index];
}

#ifdef __cplusplus
}
#endif

#endif /* LEXER_TOKEN_ARR_H */
