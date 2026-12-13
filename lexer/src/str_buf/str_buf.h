#ifndef STR_BUF_H
#define STR_BUF_H

/**
 * @file str_buf.h
 * @brief Fixed-size string buffer that lives on the stack.
 *
 * A StrBuf never allocates memory. It holds up to STR_BUF_MAX_CAP - 1
 * characters and is always null-terminated, so its @c items can be passed
 * to any function that expects a C string. The lexer uses it to build the
 * text of the token it is currently reading.
 *
 * @note Internal header, not part of the public API.
 *
 * @par Typical usage
 * @code{.c}
 * StrBuf sb;
 * strbuf_init(&sb);
 *
 * strbuf_push(&sb, 'h');
 * strbuf_push(&sb, 'i');
 * puts(sb.items);        // prints "hi"
 *
 * strbuf_clear(&sb);     // ready to be reused
 * @endcode
 */

#include <stddef.h>

/**
 * @def STR_BUF_MAX_CAP
 * @brief Size of the character array of a StrBuf, including the terminating
 *        null character.
 *
 * A StrBuf can therefore hold at most STR_BUF_MAX_CAP - 1 characters.
 */
#define STR_BUF_MAX_CAP 255

/**
 * @brief String buffer with a fixed capacity, meant to be stack allocated.
 *
 * @invariant count < STR_BUF_MAX_CAP
 * @invariant items[count] == '\0' after strbuf_init(), strbuf_push(),
 *            strbuf_push_str() and strbuf_clear()
 */
typedef struct {
    char items[STR_BUF_MAX_CAP]; /**< Characters of the string, always
                                      null-terminated. */
    size_t count; /**< Number of characters stored, which is
                                      also the index where the next one goes. */
} StrBuf;

/**
 * @brief Resets a buffer to an empty string.
 *
 * Every byte of the buffer is set to zero and the count to 0. Must be
 * called once before a StrBuf is used.
 *
 * @param sb Buffer to initialize. Does nothing if NULL.
 */
void strbuf_init(StrBuf *sb);

/**
 * @brief Appends a character at the end of the buffer.
 *
 * The buffer is left unchanged if it is full, so the text is never
 * truncated halfway through a write.
 *
 * @param sb Buffer to modify.
 * @param c  Character to append. Converted to @c char.
 *
 * @retval 0 The character was appended.
 * @retval 1 @p sb is NULL, or the buffer already holds
 *           STR_BUF_MAX_CAP - 1 characters.
 */
int strbuf_push(StrBuf *sb, const int c);

/**
 * @brief Overwrites the character stored at a given index.
 *
 * @warning The count is not updated. Writing past the current end does not
 *          make the string longer, so this is only meant for replacing
 *          characters that are already part of the string.
 *
 * @param sb Buffer to modify.
 * @param c  Character to store.
 * @param i  Index to overwrite. Must be smaller than STR_BUF_MAX_CAP - 1.
 *
 * @retval 0 The character was stored.
 * @retval 1 @p sb is NULL, or @p i is out of range.
 */
int strbuf_set(StrBuf *sb, const char c, const size_t i);

/**
 * @brief Empties the buffer.
 *
 * Every byte is set to zero and the count to 0. The buffer can be used again
 * afterwards without calling strbuf_init().
 *
 * @param sb Buffer to clear. Does nothing if NULL.
 */
void strbuf_clear(StrBuf *sb);

/**
 * @brief Appends every character of a C string.
 *
 * Characters are appended one by one until the string ends or the buffer is
 * full. If the buffer fills up, the characters that fit stay in the buffer.
 *
 * @param sb Buffer to modify.
 * @param s  Null-terminated string to append.
 *
 * @retval 0 The whole string was appended.
 * @retval 1 @p sb or @p s is NULL, or the string did not fit completely.
 */
int strbuf_push_str(StrBuf *sb, const char *s);

#endif
