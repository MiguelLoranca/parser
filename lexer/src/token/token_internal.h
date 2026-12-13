#ifndef LEXER_TOKEN_INTERNAL_H
#define LEXER_TOKEN_INTERNAL_H

/**
 * @file token_internal.h
 * @brief Helpers used by the lexer to build tokens and classify text.
 *
 * @note Internal header, not part of the public API.
 */

#include "lexer/token.h"
#include "str_buf/str_buf.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Fills a Token from a type, a text and a position.
 *
 * The text is copied into the token. If it does not fit in
 * TOKEN_LEXEME_MAX_CAP - 1 characters, a message is printed to stderr, the
 * lexeme is truncated and the type is replaced by TOK_INVALID.
 *
 * @pre @p t and @p word are not NULL.
 *
 * @param t    Token to fill.
 * @param type Type to give the token.
 * @param word Text of the token. Must be null-terminated.
 * @param line Line where the token starts, counting from 1.
 * @param col  Column where the token starts, counting from 1.
 */
void token_init_type(Token *t, TokenType type, const StrBuf *word,
                     const int line, const int col);

/**
 * @brief Checks whether a string is a number, using strtod().
 *
 * The whole string must be consumed by strtod(), apart from trailing
 * whitespace. This means that anything strtod() accepts is a number here,
 * including forms such as "1e5", "0x1F", "inf" and "nan". It is also
 * affected by the current locale.
 *
 * @param s String to check. May be NULL.
 *
 * @return true if @p s is a number, false if it is NULL, empty, not fully
 *         numeric, or out of the range of a double.
 */
bool is_number(const char *s);

/**
 * @brief Checks whether a character is a decimal digit.
 *
 * @param c Character to check, as returned by fgetc().
 *
 * @return true if @p c is between '0' and '9'.
 */
bool is_digit(const int c);

/**
 * @brief Checks whether a character is an ASCII letter.
 *
 * Underscores and digits are not letters.
 *
 * @param c Character to check, as returned by fgetc().
 *
 * @return true if @p c is between 'a' and 'z' or between 'A' and 'Z'.
 */
bool is_letter(const int c);

/**
 * @brief Looks a string up among the operators and delimiters.
 *
 * Matches the rows of tok_definitions whose category is CAT_OPERATOR or
 * CAT_DELIMITER and whose lexeme is equal to @p s.
 *
 * @param s         String to look up.
 * @param found_idx Receives the index of the matching row, which is also its
 *                  TokenType. May be NULL if the index is not needed. Left
 *                  untouched when nothing matches.
 *
 * @return true if @p s is an operator or a delimiter.
 */
bool is_operator(const char *s, size_t *found_idx);

/**
 * @brief Looks a string up among the keywords.
 *
 * Matches the rows of tok_definitions whose category is CAT_KEYWORD and
 * whose lexeme is equal to @p s.
 *
 * @param s   String to look up.
 * @param idx Receives the index of the matching row, which is also its
 *            TokenType. May be NULL if the index is not needed. Left
 *            untouched when nothing matches.
 *
 * @return true if @p s is a keyword.
 */
bool is_keyword(const char *s, size_t *idx);

/**
 * @brief Checks whether every character of a text is a letter.
 *
 * @param items Characters to check.
 * @param len   Number of characters to check.
 *
 * @return true if all the first @p len characters are letters, which
 *         includes the case where @p len is 0.
 */
bool all_letters(const char *items, const size_t len);

#endif
