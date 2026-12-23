#ifndef TOKEN_CONVERT_H
#define TOKEN_CONVERT_H

#include "parser/ast.h"
#include "lexer/token.h"

bool assop_from_token(TokenType type, AssignOp *op);
bool binop_precedence_climbing(TokenType type, BinaryOp *op, int *prec);

bool int_from_token(const Token *t, int *out);
bool long_from_token(const Token *t, long *out);
bool float_from_token(const Token *t, double *out);

#endif // TOKEN_CONVERT_H
