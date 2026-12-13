#include "lexer/token_arr.h"

#include "alloc/alloc.h"
#include "lexer/token.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

TokenArr *token_arr_init(const size_t cap)
{
    if (cap == 0) {
        return NULL;
    }

    TokenArr *token_arr = xmalloc(sizeof *token_arr);
    Token *items = xmalloc(cap * sizeof *items);

    token_arr->items = items;
    token_arr->capacity = cap;
    token_arr->length = 0;

    return token_arr;
}

TokenArrStatus token_arr_deinit(TokenArr **token_arr)
{
    if (!token_arr || !*token_arr) {
        return TOKENARR_WRONG_PTR;
    }

    free((*token_arr)->items);
    free(*token_arr);
    *token_arr = NULL;

    return TOKENARR_OK;
}

TokenArrStatus token_arr_append(TokenArr *token_arr, const Token *item)
{
    if (!token_arr || !item) {
        return TOKENARR_WRONG_PTR;
    }

    if (token_arr->length >= token_arr->capacity) {
        if (token_arr->capacity > SIZE_MAX / 2) {
            return TOKENARR_ERR_OVERFLOW;
        }

        size_t new_capacity = token_arr->capacity * 2;
        Token *new_items =
            xrealloc(token_arr->items, new_capacity * sizeof *new_items);

        token_arr->items = new_items;
        token_arr->capacity = new_capacity;
    }

    token_arr->items[token_arr->length] = *item;
    token_arr->length++;

    return TOKENARR_OK;
}

TokenArrStatus token_arr_remove(TokenArr *token_arr, const size_t index)
{
    if (!token_arr) {
        return TOKENARR_WRONG_PTR;
    }

    if (index >= token_arr->length) {
        return TOKENARR_IDX_OUT_OF_BOUNDS;
    }

    TokenArrStatus status = TOKENARR_OK;
    for (size_t i = index; i < token_arr->length - 1; ++i) {
        status = token_arr_swap(token_arr, i, i + 1);
        if (status != TOKENARR_OK) {
            return status;
        }
    }

    token_arr->length--;

    return TOKENARR_OK;
}

TokenArrStatus token_arr_println(const TokenArr *token_arr)
{
    if (!token_arr) {
        return TOKENARR_WRONG_PTR;
    }

    for (size_t i = 0; i < token_arr->length; ++i) {
        token_println(&token_arr->items[i]);
    }

    printf("\n");
    return TOKENARR_OK;
}
