#include <lexer/lexer.h>

#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.c>\n", argv[0]);
        return 1;
    }

    Lexer *l = lexer_lex(argv[1]);
    if (!l) {
        fprintf(stderr, "Could not open or tokenize %s\n", argv[1]);
        return 1;
    }

    TokenArrStatus status = TOKENARR_OK;
    if ((status = token_arr_println(lexer_tokens(l))) != TOKENARR_OK) {
        fprintf(stderr, "Error status: %d\n", status);
    }

    lexer_deinit(&l);
    return 0;
}
