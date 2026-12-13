#ifndef LEXER_TOKEN_H
#define LEXER_TOKEN_H

/**
 * @file token.h
 * @brief Token types and the Token structure produced by the lexer.
 *
 * A Token is a single lexical unit of the source file: its type, its text
 * and the position where it starts. Tokens are plain values with no
 * pointers, so they can be copied freely and need no cleanup.
 *
 * @par Typical usage
 * @code{.c}
 * Token tok;
 * if (token_arr_get(tokens, 0, &tok) == TOKENARR_OK) {
 *     if (tok.type == TOK_KW_INT) {
 *         printf("int found at %d:%d\n", tok.line, tok.col);
 *     }
 *     token_println(&tok);
 * }
 * @endcode
 */

/**
 * @def TOKEN_LEXEME_MAX_CAP
 * @brief Size of the lexeme buffer of a Token, including the terminating
 *        null character.
 *
 * A lexeme can therefore hold at most TOKEN_LEXEME_MAX_CAP - 1 characters.
 */
#define TOKEN_LEXEME_MAX_CAP 35

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Every kind of token the lexer can produce.
 *
 * The values are grouped by category: delimiters, operators, literals,
 * keywords and special tokens. The last group also holds the error tokens
 * used to report malformed input.
 */
typedef enum {
    /** @name Delimiters */
    /** @{ */
    TOK_LPAREN, /**< Left parenthesis. */
    TOK_RPAREN, /**< Right parenthesis. */
    TOK_LBRACE, /**< Left brace. */
    TOK_RBRACE, /**< Right brace. */
    TOK_LBRACKET, /**< Left bracket. */
    TOK_RBRACKET, /**< Right bracket. */
    TOK_COMMA, /**< Comma. */
    TOK_DOT, /**< Dot. */
    TOK_COLON, /**< Colon. */
    TOK_SEMICOLON, /**< Semicolon. */
    /** @} */

    /** @name Arithmetic operators */
    /** @{ */
    TOK_PLUS, /**< Addition or unary plus. */
    TOK_MINUS, /**< Subtraction or unary minus. */
    TOK_STAR, /**< Multiplication or pointer symbol. */
    TOK_SLASH, /**< Division. */
    TOK_MODULO, /**< Remainder. */
    /** @} */

    /** @name Assignment operators */
    /** @{ */
    TOK_ASSIGN, /**< Plain assignment. */
    TOK_ADD_ASSIGN, /**< Addition assignment. */
    TOK_SUB_ASSIGN, /**< Subtraction assignment. */
    TOK_MUL_ASSIGN, /**< Multiplication assignment. */
    TOK_DIV_ASSIGN, /**< Division assignment. */
    TOK_MOD_ASSIGN, /**< Remainder assignment. */
    TOK_BIT_AND_ASSIGN, /**< Bitwise AND assignment. */
    TOK_BIT_OR_ASSIGN, /**< Bitwise OR assignment. */
    TOK_BIT_XOR_ASSIGN, /**< Bitwise XOR assignment. */
    TOK_LSHIFT_ASSIGN, /**< Left shift assignment. */
    TOK_RSHIFT_ASSIGN, /**< Right shift assignment. */
    /** @} */

    /** @name Bitwise operators */
    /** @{ */
    TOK_LSHIFT, /**< Left shift. */
    TOK_RSHIFT, /**< Right shift. */
    TOK_BIT_AND, /**< Bitwise AND or address-of. */
    TOK_BIT_OR, /**< Bitwise OR. */
    TOK_BIT_NOT, /**< Bitwise NOT. */
    TOK_BIT_XOR, /**< Bitwise XOR. */
    /** @} */

    /** @name Logical and comparison operators */
    /** @{ */
    TOK_AND, /**< Logical AND. */
    TOK_OR, /**< Logical OR. */
    TOK_NOT, /**< Logical NOT. */
    TOK_EQ, /**< Equality. */
    TOK_NOT_EQ, /**< Inequality. */
    TOK_LESS, /**< Less than. */
    TOK_GREATER, /**< Greater than. */
    TOK_LESS_EQ, /**< Less than or equal to. */
    TOK_GREATER_EQ, /**< Greater than or equal to. */
    /** @} */

    /** @name Other operators */
    /** @{ */
    TOK_INCREMENT, /**< Increment. */
    TOK_DECREMENT, /**< Decrement. */
    TOK_VARARGS, /**< Token-pasting operator (two hash characters). Despite the
                   name, it is not the @c ... variadic marker, which is not
                   lexed as a single token. */
    /** @} */

    /** @name Literals */
    /** @{ */
    TOK_IDENTIFIER, /**< Identifier that is not a keyword. */
    TOK_INTEGER, /**< Integer literal. */
    TOK_FLOAT, /**< Floating-point literal. */
    TOK_CHAR, /**< Character literal. */
    TOK_STRING, /**< String literal. */
    /** @} */

    /** @name Core keywords (C89, plus inline and restrict from C99) */
    /** @{ */
    TOK_KW_AUTO, /**< The @c auto keyword. */
    TOK_KW_BREAK, /**< The @c break keyword. */
    TOK_KW_CASE, /**< The @c case keyword. */
    TOK_KW_CHAR, /**< The @c char keyword. */
    TOK_KW_CONST, /**< The @c const keyword. */
    TOK_KW_CONTINUE, /**< The @c continue keyword. */
    TOK_KW_DEFAULT, /**< The @c default keyword. */
    TOK_KW_DO, /**< The @c do keyword. */
    TOK_KW_DOUBLE, /**< The @c double keyword. */
    TOK_KW_ELSE, /**< The @c else keyword. */
    TOK_KW_ENUM, /**< The @c enum keyword. */
    TOK_KW_EXTERN, /**< The @c extern keyword. */
    TOK_KW_FLOAT, /**< The @c float keyword. */
    TOK_KW_FOR, /**< The @c for keyword. */
    TOK_KW_GOTO, /**< The @c goto keyword. */
    TOK_KW_IF, /**< The @c if keyword. */
    TOK_KW_INLINE, /**< The @c inline keyword. */
    TOK_KW_INT, /**< The @c int keyword. */
    TOK_KW_LONG, /**< The @c long keyword. */
    TOK_KW_REGISTER, /**< The @c register keyword. */
    TOK_KW_RESTRICT, /**< The @c restrict keyword. */
    TOK_KW_RETURN, /**< The @c return keyword. */
    TOK_KW_SHORT, /**< The @c short keyword. */
    TOK_KW_SIGNED, /**< The @c signed keyword. */
    TOK_KW_SIZEOF, /**< The @c sizeof keyword. */
    TOK_KW_STATIC, /**< The @c static keyword. */
    TOK_KW_STRUCT, /**< The @c struct keyword. */
    TOK_KW_SWITCH, /**< The @c switch keyword. */
    TOK_KW_TYPEDEF, /**< The @c typedef keyword. */
    TOK_KW_UNION, /**< The @c union keyword. */
    TOK_KW_UNSIGNED, /**< The @c unsigned keyword. */
    TOK_KW_VOID, /**< The @c void keyword. */
    TOK_KW_VOLATILE, /**< The @c volatile keyword. */
    TOK_KW_WHILE, /**< The @c while keyword. */
    /** @} */

    /** @name C99 and C11 keywords */
    /** @{ */
    TOK_KW_BOOL, /**< The @c _Bool keyword. */
    TOK_KW_COMPLEX, /**< The @c _Complex keyword. */
    TOK_KW_IMAGINARY, /**< The @c _Imaginary keyword. */
    TOK_KW_ALIGNAS, /**< The @c _Alignas keyword. */
    TOK_KW_ALIGNOF, /**< The @c _Alignof keyword. */
    TOK_KW_ATOMIC, /**< The @c _Atomic keyword. */
    TOK_KW_GENERIC, /**< The @c _Generic keyword. */
    TOK_KW_NORETURN, /**< The @c _Noreturn keyword. */
    TOK_KW_STATIC_ASSERT, /**< The @c _Static_assert keyword. */
    TOK_KW_THREAD_LOCAL, /**< The @c _Thread_local keyword. */
    /** @} */

    /** @name Special tokens */
    /** @{ */
    TOK_EOF, /**< End of the input. Its lexeme is empty. */
    TOK_ARROW, /**< Member access through a pointer. */
    TOK_HASH, /**< Hash symbol. */
    TOK_CONDITIONAL, /**< Question mark of the conditional operator. */
    /** @} */

    /** @name Error tokens
     *  Malformed input is reported with these tokens instead of failing.
     */
    /** @{ */
    TOK_INVALID, /**< Unrecognized character or oversized lexeme. */
    TOK_INVALID_NUMBER, /**< Malformed numeric literal. */
    TOK_INVALID_STR, /**< Malformed or unterminated string literal. */
    TOK_INVALID_CHAR, /**< Malformed or unterminated character literal. */
    TOK_INVALID_SUFFIX, /**< Invalid suffix on a numeric literal. */
    TOK_UNTERMINATED_COMMENT, /**< Block comment that is never closed. */
    /** @} */
} TokenType;

/**
 * @brief A single lexical unit found in the source file.
 *
 * The structure holds its text inline, so it can be copied by value and
 * never needs to be freed.
 *
 * @todo Add an error code or message for tokens that report invalid input.
 */
typedef struct {
    /** Kind of token, one of the values of TokenType. */
    TokenType type;

    /**
     * @brief Text of the token as written in the source, always
     *        null-terminated.
     *
     * - Quotes are not included: the string "hi" is stored as hi, and the
     *   character 'a' is stored as a.
     * - Escape sequences are kept as written: a backslash followed by n is
     *   stored as two characters, not as a newline.
     * - The TOK_EOF token has an empty lexeme.
     * - Text longer than TOKEN_LEXEME_MAX_CAP - 1 characters is truncated
     *   and the token is reported as TOK_INVALID.
     *
     * @todo Change this to a char pointer and add a length field, so that
     *       lexemes are not limited to a fixed size.
     */
    char lexeme[TOKEN_LEXEME_MAX_CAP];

    /** Line where the token starts, counting from 1. */
    int line;

    /** Column of the first character of the token, counting from 1. */
    int col;
} Token;

/**
 * @brief Prints a token to stdout on a single line.
 *
 * The output looks like "[ 3:7 ]    KW_INT(int)": the line and column, the
 * type name given by token_type_to_str(), and the lexeme between
 * parentheses.
 *
 * @pre @p t is not NULL.
 *
 * @param t Token to print.
 *
 * @see token_type_to_str()
 */
void token_println(const Token *t);

/**
 * @brief Gives the printable name of a token type.
 *
 * The name is the enumerator without its TOK_ prefix, for example "PLUS",
 * "KW_INT" or "EOF". It is meant for printing and debugging.
 *
 * @note The returned string is owned by the library. Do not modify it or
 *       free it.
 *
 * @param t Token type to look up.
 *
 * @return A string literal with the name of the type, or "UNKNOWN" if
 *         @p t is not a valid TokenType value.
 */
const char *token_type_to_str(TokenType t);

#ifdef __cplusplus
}
#endif

#endif /* LEXER_TOKEN_H */
