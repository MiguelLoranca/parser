#ifndef LEXER_LEXER_H
#define LEXER_LEXER_H

/**
 * @file lexer.h
 * @brief Public entry point of the lexer library.
 *
 * The lexer reads a source file and splits it into an array of tokens.
 * Whitespace and comments are discarded, everything else becomes a token.
 *
 * @par Typical usage
 * @code{.c}
 * Lexer *l = lexer_lex("main.src");
 * if (l == NULL) {
 *     return 1;               // file could not be opened or lexed
 * }
 *
 * const TokenArr *tokens = lexer_tokens(l);
 * // ... read the tokens (see lexer/token_arr.h) ...
 *
 * lexer_deinit(&l);           // frees everything and sets l to NULL
 * @endcode
 *
 * @par Ownership
 * The Lexer owns its token array. Callers must never free the array or its
 * tokens directly. Pointers into the array remain valid only until
 * lexer_deinit() is called; tokens copied by value (for example through
 * token_arr_get()) remain valid afterwards.
 *
 * @par Error handling
 * - If the file cannot be opened, or lexing cannot complete,
 *   lexer_lex() returns NULL.
 * - Malformed input does not cause a failure. It is reported in the token
 *   stream as one of the error tokens: TOK_INVALID, TOK_INVALID_NUMBER,
 *   TOK_INVALID_STR, TOK_INVALID_CHAR, TOK_INVALID_SUFFIX or
 *   TOK_UNTERMINATED_COMMENT.
 * - If memory is exhausted, the program is terminated. The library never
 *   returns NULL because of an allocation failure.
 */

#include "lexer/token_arr.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Opaque lexer handle.
 *
 * The fields of this structure are private to the library and can only be
 * accessed through the functions declared in this header.
 */
typedef struct Lexer Lexer;

/**
 * @brief Reads a file and splits its contents into tokens.
 *
 * Whitespace and comments are skipped, except for a block comment that is
 * never closed, which is reported as TOK_UNTERMINATED_COMMENT. Malformed
 * input does not make the call fail; it is reported as one of the error
 * tokens (TOK_INVALID, TOK_INVALID_NUMBER, TOK_INVALID_STR,
 * TOK_INVALID_CHAR, TOK_INVALID_SUFFIX or TOK_UNTERMINATED_COMMENT) so
 * that the caller can inspect and report it.
 *
 * @pre  @p path is a non-NULL, null-terminated string.
 * @post On success, the caller owns the returned Lexer and must release it
 *       with lexer_deinit().
 *
 * @note On memory exhaustion the program is terminated instead of this
 *       function returning NULL. A NULL return therefore always indicates
 *       an I/O or lexing failure.
 *
 * @param path Path of the file to be lexed.
 *
 * @return A heap-allocated Lexer, or NULL if the file cannot be opened or
 *         tokenization cannot complete.
 *
 * @see lexer_tokens()
 * @see lexer_deinit()
 */
Lexer *lexer_lex(const char *path);

/**
 * @brief Frees a Lexer and all of its tokens.
 *
 * Passing NULL, or the address of a pointer that already holds NULL, is
 * safe and has no effect. Calling this function twice on the same variable
 * is therefore harmless.
 *
 * @post The pointer referenced by @p l is set to NULL.
 *
 * @warning Every pointer obtained from lexer_tokens(), and every pointer
 *          into the token array, is invalid after this call. Tokens copied
 *          by value (for example through token_arr_get()) remain valid.
 *
 * @param l Address of the Lexer pointer to free.
 */
void lexer_deinit(Lexer **l);

/**
 * @brief Provides read-only access to the tokens produced by lexer_lex().
 *
 * The returned array belongs to the Lexer. It must not be modified, freed,
 * or passed to token_arr_deinit(). It remains valid until lexer_deinit() is
 * called on @p l.
 *
 * @param l A Lexer returned by lexer_lex(). May be NULL.
 *
 * @return Read-only pointer to the token array, or NULL if @p l is NULL.
 */
const TokenArr *lexer_tokens(const Lexer *l);

#ifdef __cplusplus
}
#endif

#endif /* LEXER_LEXER_H */
