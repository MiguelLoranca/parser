#ifndef PARSER_H
#define PARSER_H

#include "../lexer/include/lexer/token_arr.h"
#include "../lexer/include/lexer/lexer.h"
#include "../utils/arena.h"

#include <stdbool.h>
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

const Token *Parser_peek(const Parser *p);
const Token *Parser_peek_ahead(const Parser *p,
                               size_t n); // n tokens ahead (0 = current)
const Token *Parser_advance(Parser *p); // return current, then move forward
bool Parser_check(const Parser *p, TokenType kind); // is current of this kind?
bool Parser_match(Parser *p,
                  TokenType kind); // if so, consume it and return true
const Token *Parser_expect(Parser *p,
                           TokenType kind); // consume or report error (NULL)

#endif // PARSER_H
