#include <lexer/lexer.h>

#include <stdio.h>

#define DEFAULT_PATH "source.c"

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("used the default example file 'source.c'\n"
               "for a specified path must run > ./build/parser <path>\n");
    }

    const char *path = DEFAULT_PATH;

    if (argc == 2) {
        path = argv[1];
    }

    Lexer *l = lexer_lex(path);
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
