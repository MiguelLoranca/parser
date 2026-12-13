#ifndef LEXER_INTERNAL_H
#define LEXER_INTERNAL_H

/**
 * @file lexer_internal.h
 * @brief Private definition of the Lexer structure and its low-level
 *        character reader.
 *
 * The public header lexer/lexer.h only declares Lexer as an opaque type.
 * Its fields are defined here so that lexer.c and lexer_scan.c can share
 * them.
 *
 * @note Internal header, not part of the public API.
 */

#include "lexer/lexer.h"
#include "lexer/token_arr.h"
#include "str_buf/str_buf.h"

#include <stdbool.h>
#include <stdio.h>

/**
 * @def INIT_TOKEN_CAP
 * @brief Number of token slots reserved when a Lexer is created. The array
 *        grows on its own after that.
 */
#define INIT_TOKEN_CAP 30

/**
 * @brief State of a lexer while it reads a file.
 *
 * The lexer looks at three characters at a time: @c cur, @c peek and
 * @c peek2. They hold EOF once the end of the file has been reached.
 *
 * @invariant cur_line >= 1 and cur_col >= 0
 */
struct Lexer {
    /**< File being lexed. Closed by lexer_deinit(). */
    FILE *file;

    /**< Character being looked at. */
    int cur;

    /**< Character right after @c cur. */
    int peek;

    /**< Character right after @c peek. */
    int peek2;

    /**< Line where @c cur is, counting from 1. */
    int cur_line;

    /**< Column where @c cur is, counting from 1. A newline
         is reported at column 0 of the line it ends. */
    int cur_col;

    /**< Line where the token being read started. */
    int tok_start_line;

    /**< Column where the token being read started. */
    int tok_start_col;

    /**< Text of the token being read. */
    StrBuf cur_word;

    /**< true if @c cur_word filled up and some characters
         were dropped. */
    bool overflow;

    /**< Tokens produced so far. Owned by the Lexer. */
    TokenArr *tokens;

    /**< Amount of errors found in the lexing process. */
    int err_count;
};

/**
 * @brief Moves the lexer one character forward.
 *
 * Shifts @c cur, @c peek and @c peek2, reads a new character into
 * @c peek2 and updates the line and column of @c cur. When @c cur becomes a
 * newline, the line counter increases and the column is set to 0, so the
 * next character is at column 1.
 *
 * @pre @p l is not NULL and its file is open.
 *
 * @param l Lexer to advance.
 */
void lexer_advance(Lexer *l);

#endif
