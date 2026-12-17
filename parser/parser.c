#include "parser.h"
#include "../lexer/include/lexer/token_arr.h"
#include "../lexer/include/lexer/lexer.h"

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>

#define ARENA_IMPLEMENTATION
#include "../utils/arena.h"

int Parser_init(Parser *p, const char *src_path)
{
    Lexer *l = lexer_lex(src_path);
    if (!l) {
        fprintf(stderr, "Could not open or tokenize %s\n", src_path);
        return 1;
    }

    TokenArrStatus status = TOKENARR_OK;
    if ((status = token_arr_println(lexer_tokens(l))) != TOKENARR_OK) {
        fprintf(stderr, "Error status: %d\n", status);
        return 1;
    }

    p->tokens = lexer_tokens(l);
    p->tok_pos = (size_t)0;

    // initialized by the AST_init function
    p->a = NULL;

    lexer_deinit(&l);

    return 0;
}
