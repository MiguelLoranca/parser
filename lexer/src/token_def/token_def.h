#ifndef TOKEN_DEF_H
#define TOKEN_DEF_H

/**
 * @file token_def.h
 * @brief Table that describes every TokenType: its name, its text and its
 *        category.
 *
 * The table is the single place where the spelling of operators, delimiters
 * and keywords is defined. The lexer searches it to recognize them, and
 * token_type_to_str() reads it to print token names.
 *
 * @note Internal header, not part of the public API.
 */

#include "lexer/token.h"

#include <stddef.h>

/**
 * @brief Group a TokenDef belongs to.
 *
 * The lookup functions use it to tell apart entries that share the same
 * kind of search, for example is_keyword() only considers CAT_KEYWORD rows.
 */
typedef enum {
    CAT_DELIMITER, /**< Punctuation such as parentheses, braces and commas. */
    CAT_OPERATOR, /**< Operators, including the arrow, hash and the
                        conditional mark. */
    CAT_KEYWORD, /**< Reserved words of the language. */
    CAT_LITERAL, /**< Identifiers and literal values. They have no fixed
                        lexeme. */
    CAT_SPECIAL, /**< End of input and error tokens. They have no fixed
                        lexeme. */
} TokenCategory;

/**
 * @brief Description of a single TokenType.
 *
 * Every TokenType has exactly one row in tok_definitions.
 */
typedef struct {
    /**
     * Name used when printing the token, without the TOK_ prefix
     * (for example "LPAREN" or "KW_INT").
     */
    const char *display_name;

    /**
     * Fixed text of the token as it appears in the source (for example "("
     * or "int"), or NULL when the token has no fixed text, as with
     * identifiers, numbers and error tokens.
     */
    const char *lexeme;

    /** TokenType this row describes. Always equal to the row's index. */
    TokenType type;

    /** Group the token belongs to. */
    TokenCategory category;
} TokenDef;

/**
 * @brief Table with one TokenDef for every TokenType.
 *
 * The table is indexed by TokenType, so @c tok_definitions[TOK_PLUS]
 * describes TOK_PLUS. A compile-time check in token_def.c ensures that no
 * TokenType is missing. Its length is given by tok_definitions_len.
 */
extern const TokenDef tok_definitions[];

/**
 * @brief Number of rows in tok_definitions.
 */
extern const size_t tok_definitions_len;

#endif
