/**
 * @file parser.h
 * @brief Parser state and token-stream helpers.
 */
#ifndef PARSER_H
#define PARSER_H

#include "lexer/token_arr.h"
#include "lexer/lexer.h"

#include "utils/arena.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief State of the recursive-descent parser. */
typedef struct {
    Lexer *lexer; /**< Lexer that produces the tokens. */
    const TokenArr *tokens; /**< Token stream being parsed. */
    size_t tok_pos; /**< Index of the current token. */
    size_t loop_depth; /**< Enclosing loops; 0 outside any loop. */

    /** Borrowed pointer to the AST's arena, set by AST_parse(). */
    Arena *a;
} Parser;

/**
 * @brief Initializes a parser for a source file.
 *
 * @param p        Parser to initialize.
 * @param src_path Path of the source file.
 * @return 0 on success, nonzero on failure.
 */
int Parser_init(Parser *p, const char *src_path);

/**
 * @brief Releases the resources held by the parser.
 *
 * The arena is not freed, since it belongs to the AST.
 *
 * @param p Parser to release.
 */
void Parser_deinit(Parser *p);

/**
 * @brief Returns the current token without consuming it.
 *
 * @param p Parser.
 * @return The current token, or NULL if there is none.
 */
const Token *Parser_peek(const Parser *p);

/**
 * @brief Looks ahead in the token stream without consuming.
 *
 * @param p Parser.
 * @param n Offset from the current token (0 is the current one).
 * @return The token at that offset, or NULL if there is none.
 */
const Token *Parser_peek_ahead(const Parser *p, size_t n);

/**
 * @brief Consumes the current token.
 *
 * @param p Parser.
 * @return The consumed token, or NULL if there is none.
 */
const Token *Parser_advance(Parser *p);

/**
 * @brief Tests the type of the current token without consuming it.
 *
 * @param p    Parser.
 * @param kind Expected token type.
 * @return True if the current token has that type.
 */
bool Parser_check(const Parser *p, TokenType kind);

/**
 * @brief Consumes the current token if it has the given type.
 *
 * @param p    Parser.
 * @param kind Expected token type.
 * @return True if the token was consumed.
 */
bool Parser_match(Parser *p, TokenType kind);

/**
 * @brief Consumes a required token, reporting an error if it is missing.
 *
 * @param p    Parser.
 * @param kind Required token type.
 * @return The consumed token, or NULL on mismatch.
 */
const Token *Parser_expect(Parser *p, TokenType kind);

#endif // PARSER_H
