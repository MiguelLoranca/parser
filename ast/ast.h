#ifndef AST_H
#define AST_H

#include "genccontainer_vector.h"

#include <stdio.h>

typedef enum {
    NODE_MUL,
    NODE_NEG,
    NODE_INTEGER,
    NODE_PLUS,
    NODE_ID
} NodeKind;

typedef struct ASTNode ASTNode;

VEC_DEFINE(ASTNode *, ASTNodeVec)

typedef struct {
    // ASTNodeVec children;
    ASTNode *lhs;
    ASTNode *rhs;
} Multiplication;

typedef struct {
    ASTNode *lhs;
    ASTNode *rhs;
} Negative;

typedef struct {
    ASTNode *lhs;
    ASTNode *rhs;
} Addition;

struct ASTNode {
    NodeKind kind;
    union {
        Multiplication mul;
        Negative neg;
        int num;
        Addition add;
        char *id;
    } data;
};

static void ASTNode_print(ASTNode *const *elem)
{
    const ASTNode *node = *elem;
    printf("%d ", node->kind);
}

#endif
