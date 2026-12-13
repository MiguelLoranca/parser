#include "lexer/lexer.h"
#include "lexer/token_arr.h"

#include <stdio.h>
#include <stdlib.h>

#define DEFAULT_PATH "examples/source.c"

int main(int argc, char **argv)
{
    const char *path = DEFAULT_PATH;

    if (argc == 2) {
        path = argv[1];
    }

    TokenArrStatus status = TOKENARR_OK;

    Lexer *lexer = lexer_lex(path);
    if (!lexer) {
        fprintf(stderr, "Failed to tokenize: %s\n", path);
        return EXIT_FAILURE;
    }

    if ((status = token_arr_println(lexer_tokens(lexer))) != TOKENARR_OK) {
        fprintf(stderr, "Failed to print tokens, status: %d\n", status);
        lexer_deinit(&lexer);
        return EXIT_FAILURE;
    }

    lexer_deinit(&lexer);

    return EXIT_SUCCESS;
}
