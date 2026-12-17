#ifndef AST_H
#define AST_H

#include "arena.h"

#include "genccontainer_vector.h"
#include "../lexer/include/lexer/token.h"
#include "../lexer/include/lexer/token_arr.h"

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
    ASSOP_SUB_ASSIGN,
} AssignOp;

typedef enum {
    UNAOP_MINUS,
    UNAOP_POST_INC,
    UNAOP_POST_DEC,
} UnaryOp;

typedef struct ASTNode ASTNode;

// might need this for future more complex structs
// VEC_DEFINE(ASTNode *, ASTNodeVec)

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

// TODO: this is fine but it's easier to do
// a example first just with a return 0;
// then int main(void) return 0;
//
// static void ASTNode_print(ASTNode *const *elem)
// {
//     const ASTNode *node = *elem;
//     printf("%d ", node->kind);
// }

typedef struct {
    ASTNode *root;
    Arena ast_arena;
} AST;

AST *ast_parse(TokenArr *tokens);
void ast_deinit(AST **ast);

// might have to move this to another file
typedef struct {
    TokenArr *tokens;
    size_t tok_pos;

    // pointer to the same arena as the AST.
    // Points to ast->arena
    Arena *a;
} Parser;

#endif
