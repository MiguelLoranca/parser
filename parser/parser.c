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

    // The arena must be initialized by the AST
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

const Token *Parser_peek_ahead(const Parser *p, size_t n)
{
    // NULL if out of range
    return token_arr_at(p->tokens, p->tok_pos + n);
}

const Token *Parser_peek(const Parser *p)
{
    return Parser_peek_ahead(p, 0);
}

const Token *Parser_advance(Parser *p)
{
    const Token *t = Parser_peek(p);
    if (t) {
        p->tok_pos++;
    }
    return t;
}

bool Parser_check(const Parser *p, TokenType type)
{
    const Token *t = Parser_peek(p);
    if (!t) {
        return false;
    }

    return t->type == type;
}

bool Parser_match(Parser *p, TokenType kind)
{
    if (Parser_check(p, kind)) {
        p->tok_pos++;
        return true;
    }
    return false;
}

const Token *Parser_expect(Parser *p, TokenType type)
{
    if (Parser_check(p, type)) {
        return Parser_advance(p);
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        fprintf(stderr, "parse error at %d:%d: unexpected token\n", -1, -1);
    }

    fprintf(stderr, "parse error at %d:%d: unexpected token\n", t->line,
            t->col);

    return NULL;
}
