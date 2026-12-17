#ifndef AST_H
#define AST_H

#include "genccontainer_vector.h"

#include <stdio.h>

typedef enum {
    NODE_INT,
    NODE_ID,
    NODE_UNARY,
    NODE_BINARY,
    NODE_ASSIGN,
    NODE_RET,
} NodeKind;

typedef enum {
    BINOP_EQ,
    BINOP_NOT_EQ,
    BINOP_GREATER,
    BINOP_LESS,
    BINOP_GREATER_EQ,
    BINOP_LESS_EQ,
    BINOP_PLUS,
    BINOP_MINUS,
    BINOP_STAR,
    BINOP_SLASH,
} BinaryOp;

typedef enum {
    ASSOP_ASSIGN,
    ASSOP_ADD_ASSIGN,
    ASSOP_SUB_ASSIGN
} AssignOp;

typedef enum {
    UNAOP_MINUS,
    UNAOP_INCREMENT,
    UNAOP_DECREMENT
} UnaryOp;

typedef struct ASTNode ASTNode;

typedef struct {
    UnaryOp op;
    ASTNode *operand;
} Unary;

typedef struct {
    ASTNode *lhs;
    ASTNode *rhs;
    BinaryOp op;
} Binary;

typedef struct {
    ASTNode *target;
    ASTNode *value;
    AssignOp op;
} Assign;

typedef struct {
    ASTNode *expr;
} Ret;

struct ASTNode {
    NodeKind kind;
    int line;
    int col;
    union {
        // primary
        int literal;
        char *id;

        Unary unary;
        Binary binary;
        Assign assign;
        Ret ret;
    } data;
};

// VEC_DEFINE(ASTNode *, ASTNodeVec)
//
// TODO: this is fine but it's easier to do
// a example first just with a return 0;
// then int main(void) return 0;
//
// typedef struct {
//     // ASTNodeVec children;
//     ASTNode *lhs;
//     ASTNode *rhs;
// } Multiplication;
//
// typedef struct {
//     ASTNode *lhs;
//     ASTNode *rhs;
// } Negative;
//
// typedef struct {
//     ASTNode *lhs;
//     ASTNode *rhs;
// } Addition;
//
// struct ASTNode {
//     NodeKind kind;
//     union {
//         Multiplication mul;
//         Negative neg;
//         int primary;
//         Addition add;
//         char *id;
//     } data;
// };
//
// ASTNode *ASTNode_parse_primary(ASTNode *cur);
// ASTNode *ASTNode_parse_return(ASTNode *cur);
// ASTNode *ASTNode_parse_expr(ASTNode *cur);
// // all the rules
//
// static void ASTNode_print(ASTNode *const *elem)
// {
//     const ASTNode *node = *elem;
//     printf("%d ", node->kind);
// }

#endif
