#ifndef PARSER_H
#define PARSER_H

#include "../lexer/include/lexer/token_arr.h"
#include "../lexer/include/lexer/lexer.h"
#include "../utils/arena.h"

#include <stddef.h>

typedef struct {
    Lexer *lexer;
    const TokenArr *tokens;
    size_t tok_pos;

    // pointer to the same arena as the AST.
    // Points to ast->arena
    Arena *a;
} Parser;

int Parser_init(Parser *p, const char *src_path);
void Parser_deinit(Parser *p);

#endif // PARSER_H
