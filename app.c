#include <lexer/lexer.h>

#include "ast/ast.h"

#include <lexer/token_arr.h>
#include <stdio.h>
#include <stdlib.h>

static const char *resolve_path(const int argc, char **argv);

int main(int argc, char **argv)
{
    const char *src_path = resolve_path(argc, argv);

    Lexer *l = lexer_lex(src_path);
    if (!l) {
        fprintf(stderr, "Could not open or tokenize %s\n", src_path);
        return 1;
    }

    TokenArrStatus status = TOKENARR_OK;
    if ((status = token_arr_println(lexer_tokens(l))) != TOKENARR_OK) {
        fprintf(stderr, "Error status: %d\n", status);
    }

    lexer_deinit(&l);

    return status == TOKENARR_OK ? 0 : 1;
}

static const char *resolve_path(const int argc, char **argv)
{
    const char *DEFAULT_PATH = "source.c";

    if (argc == 2) {
        return argv[1];
    }

    if (argc > 2) {
        fprintf(stderr, "usage > %s [path]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    fprintf(stderr, "no path was given, using default '%s'\n", DEFAULT_PATH);
    return DEFAULT_PATH;
}
