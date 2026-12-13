#ifndef LEXER_SCAN_H
#define LEXER_SCAN_H

/**
 * @file lexer_scan.h
 * @brief Recognition of a single token from the lexer's current position.
 *
 * @note Internal header, not part of the public API.
 */

#include "lexer/lexer.h"

/**
 * @brief Reads one token starting at the current character.
 *
 * Looks at @c l->cur to decide what kind of token starts there, consumes
 * all of its characters and appends the result to the token array of the
 * lexer. Whitespace and comments consume their characters but produce no
 * token, except for a block comment that is never closed, which produces
 * TOK_UNTERMINATED_COMMENT. Malformed input produces one of the error
 * tokens instead of failing.
 *
 * @par Position convention
 * On entry, @c l->cur is the first character of the token. On return,
 * @c l->cur is the last character that belongs to it (or the same
 * character, if nothing was consumed). The caller must call
 * lexer_advance() afterwards to move on to the next token.
 *
 * @pre @p l is not NULL and @c l->cur is not EOF.
 *
 * @param l Lexer to read from and to add the token to.
 */
void scan_token(Lexer *l);

#endif
