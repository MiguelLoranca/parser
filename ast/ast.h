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

// VEC_DEFINE(ASTNode *, ASTNodeVec)

// TODO: this is fine but it's easier to do
// a example first just with a return 0;
// then int main(void) return 0;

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
        int primary;
        Addition add;
        char *id;
    } data;
};

ASTNode *ASTNode_parse_primary(ASTNode *cur);
ASTNode *ASTNode_parse_return(ASTNode *cur);
ASTNode *ASTNode_parse_expr(ASTNode *cur);
// all the rules

static void ASTNode_print(ASTNode *const *elem)
{
    const ASTNode *node = *elem;
    printf("%d ", node->kind);
}

#endif
