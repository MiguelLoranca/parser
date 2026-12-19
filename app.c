#include <lexer/lexer.h>

#include "parser/parser.h"
#include "ast/ast.h"

#include <lexer/token_arr.h>
#include <stdio.h>
#include <stdlib.h>

static const char *resolve_path(const int argc, char **argv);

int main(int argc, char **argv)
{
    const char *src_path = resolve_path(argc, argv);

    Parser p;
    if (Parser_init(&p, src_path) != 0) {
        return 1;
    }

    (void)token_arr_println(lexer_tokens(p.lexer));

    AST *ast = AST_parse(&p);
    Parser_deinit(&p);
    if (!ast) {
        Parser_deinit(&p);
        return 1;
    }

    AST_print(ast, stdout);
    // use ast

    AST_deinit(&ast);

    return 0;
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
