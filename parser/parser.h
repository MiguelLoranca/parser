#ifndef PARSER_H
#define PARSER_H

#include "../lexer/include/lexer/token_arr.h"
#include "../utils/arena.h"
#include <stddef.h>

typedef struct {
    TokenArr *tokens;
    size_t tok_pos;

    // pointer to the same arena as the AST.
    // Points to ast->arena
    Arena *a;
} Parser;

#endif // PARSER_H
