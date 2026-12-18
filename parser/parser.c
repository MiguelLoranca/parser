#include "parser.h"
#include "../lexer/include/lexer/lexer.h"

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>

int Parser_init(Parser *p, const char *src_path)
{
    Lexer *l = lexer_lex(src_path);
    if (!l) {
        fprintf(stderr, "Could not open or tokenize %s\n", src_path);
        return 1;
    }

    p->lexer = l;
    p->tokens = lexer_tokens(l);
    p->tok_pos = 0;

    // must be initialized by the AST
    p->a = NULL;

    return 0;
}

void Parser_deinit(Parser *p)
{
    if (!p) {
        return;
    }

    lexer_deinit(&p->lexer);
    p->tokens = NULL;
    p->tok_pos = 0;
    p->a = NULL;
}
