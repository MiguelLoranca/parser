#ifndef AST_H
#define AST_H

#include "utils/arena.h"

#include "utils/genccontainer_vector.h"
#include "parser/parser.h"

#include <stdbool.h>
#include <stdio.h>

typedef enum {
    NODE_INT,
    NODE_FLOAT,
    NODE_CHAR,
    NODE_ID,
    NODE_UNARY,
    NODE_BINARY,
    NODE_ASSIGN,
    NODE_RET,
    NODE_CALL,
    NODE_INDEX,
    NODE_BLOCK,
    NODE_DECL,
    NODE_IF,
    NODE_FOR,
    NODE_WHILE,
    NODE_DO_WHILE,
    NODE_PARAM,
    NODE_FUNCTION,
    NODE_PROGRAM,
    NODE_BREAK,
    NODE_CONTINUE,
    NODE_EMPTY,
} NodeKind;

// TODO: encode the precedence right next to the BINOP_EQ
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
    BINOP_MOD,
    BINOP_INVALID,
} BinaryOp;

typedef enum {
    ASSOP_ASSIGN,
    ASSOP_ADD_ASSIGN,
    ASSOP_SUB_ASSIGN,
    ASSOP_INVALID,
} AssignOp;

typedef enum {
    UNAOP_MINUS,
    UNAOP_POST_INC,
    UNAOP_POST_DEC,
} UnaryOp;

typedef enum {
    TYPE_INT,
    TYPE_CHAR,
    TYPE_SHORT,
    TYPE_LONG,
    TYPE_FLOAT,
    TYPE_DOUBLE,
    TYPE_VOID,
} BaseType;

typedef struct {
    BaseType base;
    bool is_unsigned;
} DataType;

typedef struct ASTNode ASTNode;

VEC_DEFINE(ASTNode *, ASTNodeVec)

typedef struct {
    ASTNode *base;
    ASTNode *index;
} IndexExpr;

typedef struct {
    ASTNode *callee;
    ASTNode **args; // arena array, NULL wher agrc == 0
    size_t argc;
} CallExpr;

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

typedef struct {
    DataType type;
    char *id;
    ASTNode *init_expr;
    size_t arr_len;
} Decl;

typedef struct {
    ASTNode *condition;
    ASTNode *then_branch;
    ASTNode *else_branch;
} IfStmt;

typedef struct {
    ASTNode **stmts;
    size_t n_stmts;
} Block;

typedef struct {
    ASTNode **items;
    size_t n_items;
} Program;

typedef struct {
    ASTNode *init;
    ASTNode *cond;
    ASTNode *step;
    ASTNode *body;
} ForStmt;

typedef struct {
    ASTNode *cond;
    ASTNode *body;
} WhileStmt;

typedef struct {
    ASTNode *body;
    ASTNode *cond;
} DoWhileStmt;

typedef struct {
    // TODO: add a field to check if an argument is an array
    // bool is_arr;
    DataType type;
    char *id;
} Param;

typedef struct {
    DataType ret_type;
    char *id;
    ASTNode **params;
    size_t n_params;
    ASTNode *body;
} FnDecl;

struct ASTNode {
    NodeKind kind;
    int line;
    int col;
    union {
        // primary
        long i_lit;
        double f_lit; // float and double literals
        char c_lit;
        char *id;

        Unary unary;
        Binary binary;
        Assign assign;
        IndexExpr index;
        CallExpr call;
        Ret ret;
        Decl decl;
        Block block;
        IfStmt if_stmt;
        ForStmt for_stmt;
        WhileStmt while_stmt;
        DoWhileStmt do_while_stmt;

        Param param;
        FnDecl fn;

        Program program;
    } data;
};

typedef struct {
    ASTNode *root;
    Arena ast_arena;
} AST;

AST *AST_parse(Parser *p);
void AST_print(const AST *ast, FILE *out);
void AST_deinit(AST **ast);

#endif
