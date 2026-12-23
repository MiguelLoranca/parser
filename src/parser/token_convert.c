#include "token_convert.h"
#include "lexer/token.h"
#include "parser/ast.h"

#include <errno.h>
#include <limits.h>

/*
 * Precedence climbing table
 * we check if the token is a binary operator and its precedence.
 * The equivalent of the TokenType to BinaryOp is stored in op and 
 * its precedence in prec.
 * If the TokenType is not a binary operator it returns false
 * The lower the precedence the less important the operator is
 * The higher the precedence is the more important the operator is
 *
 *    operator    |   precedence
 *    == !=       |   1
 *    < > <= >=   |   2
 *    + -         |   3
 *    * / %       |   4
 */
bool binop_precedence_climbing(const TokenType type, BinaryOp *op, int *prec)
{
    switch (type) {
    case TOK_EQ:
        *op = BINOP_EQ;
        *prec = 1;
        return true;

    case TOK_NOT_EQ:
        *op = BINOP_NOT_EQ;
        *prec = 1;
        return true;

    case TOK_LESS:
        *op = BINOP_LESS;
        *prec = 2;
        return true;

    case TOK_GREATER:
        *op = BINOP_GREATER;
        *prec = 2;
        return true;

    case TOK_LESS_EQ:
        *op = BINOP_LESS_EQ;
        *prec = 2;
        return true;

    case TOK_GREATER_EQ:
        *op = BINOP_GREATER_EQ;
        *prec = 2;
        return true;

    case TOK_PLUS:
        *op = BINOP_PLUS;
        *prec = 3;
        return true;

    case TOK_MINUS:
        *op = BINOP_MINUS;
        *prec = 3;
        return true;

    case TOK_STAR:
        *op = BINOP_STAR;
        *prec = 4;
        return true;

    case TOK_SLASH:
        *op = BINOP_SLASH;
        *prec = 4;
        return true;

    case TOK_MODULO:
        *op = BINOP_MOD;
        *prec = 4;
        return true;

    default:
        return false;
    }
}

bool int_from_token(const Token *t, int *out)
{
    errno = 0;
    char *end = NULL;
    long v = strtol(t->lexeme, &end, 10);
    if (errno == ERANGE || v > INT_MAX || v < INT_MIN || *end != '\0') {
        fprintf(stderr, "[ %d:%d ] invalid integer literal\n", t->line, t->col);
        return false;
    }

    *out = (int)v;
    return true;
}

bool long_from_token(const Token *t, long *out)
{
    errno = 0;
    char *end = NULL;
    long v = strtol(t->lexeme, &end, 10);
    if (errno == ERANGE || *end != '\0') {
        fprintf(stderr, "[ %d:%d ] invalid integer literal\n", t->line, t->col);
        return false;
    }

    *out = v;
    return true;
}

bool float_from_token(const Token *t, double *out)
{
    errno = 0;
    char *end = NULL;
    double v = strtod(t->lexeme, &end);
    bool ok = errno != ERANGE && end != t->lexeme;
    if (ok && (*end == 'f' || *end == 'F')) {
        end++;
    }
    if (!ok || *end != '\0') {
        fprintf(stderr, "[ %d:%d ] invalid floating literal\n", t->line,
                t->col);
        return false;
    }

    *out = v;
    return true;
}

bool is_node_left_val(const ASTNode *n)
{
    return n->kind == NODE_ID || n->kind == NODE_INDEX;
}

bool assop_from_token(const TokenType type, AssignOp *op)
{
    switch (type) {
    case TOK_ASSIGN:
        *op = ASSOP_ASSIGN;
        return true;

    case TOK_ADD_ASSIGN:
        *op = ASSOP_ADD_ASSIGN;
        return true;

    case TOK_SUB_ASSIGN:
        *op = ASSOP_SUB_ASSIGN;
        return true;

    default:
        return false;
    }
}
