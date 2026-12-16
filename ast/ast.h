#ifndef AST_H
#define AST_H

#include "genccontainer_vector.h"

typedef struct ASTNode ASTNode;

struct ASTNode {
    union {
        char *assign_operator;
        int datatype;

        int primary;
        struct {
            int lhs;
            char op[2];
        } unary;
        struct {
            int lhs;
            char asign_op[2];
        } expr;

        int return_val;

    } data;
};

#endif
