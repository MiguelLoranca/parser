/**
 * @file ast.h
 * @brief Abstract syntax tree (AST) types and the parser entry points.
 *
 * All nodes, child arrays and identifier strings live in the arena owned by
 * ::AST, so they are released together by AST_deinit().
 */
#ifndef AST_H
#define AST_H

#include "utils/arena.h"

#include "utils/genccontainer_vector.h"
#include "parser/parser.h"

#include <stdbool.h>
#include <stdio.h>

/** @brief Kind of an AST node. Selects the valid member of ASTNode::data. */
typedef enum {
    NODE_INT,      /**< Integer literal (`data.i_lit`). */
    NODE_FLOAT,    /**< Floating-point literal (`data.f_lit`). */
    NODE_CHAR,     /**< Character literal (`data.c_lit`). */
    NODE_ID,       /**< Identifier (`data.id`). */
    NODE_UNARY,    /**< Unary operation (`data.unary`). */
    NODE_BINARY,   /**< Binary operation (`data.binary`). */
    NODE_ASSIGN,   /**< Assignment (`data.assign`). */
    NODE_RET,      /**< `return` statement (`data.ret`). */
    NODE_CALL,     /**< Function call (`data.call`). */
    NODE_INDEX,    /**< Array indexing (`data.index`). */
    NODE_BLOCK,    /**< Brace-enclosed block (`data.block`). */
    NODE_DECL,     /**< Variable or array declaration (`data.decl`). */
    NODE_IF,       /**< `if` statement (`data.if_stmt`). */
    NODE_FOR,      /**< `for` loop (`data.for_stmt`). */
    NODE_WHILE,    /**< `while` loop (`data.while_stmt`). */
    NODE_DO_WHILE, /**< `do ... while` loop (`data.do_while_stmt`). */
    NODE_PARAM,    /**< Function parameter (`data.param`). */
    NODE_FUNCTION, /**< Function definition (`data.fn`). */
    NODE_PROGRAM,  /**< Root of the tree (`data.program`). */
    NODE_BREAK,    /**< `break` statement. No data. */
    NODE_CONTINUE, /**< `continue` statement. No data. */
    NODE_EMPTY,    /**< Lone `;`. No data. */
} NodeKind;

/** @brief Binary operators. */
typedef enum {
    BINOP_EQ,         /**< `==` */
    BINOP_NOT_EQ,     /**< `!=` */
    BINOP_GREATER,    /**< `>` */
    BINOP_LESS,       /**< `<` */
    BINOP_GREATER_EQ, /**< `>=` */
    BINOP_LESS_EQ,    /**< `<=` */
    BINOP_PLUS,       /**< `+` */
    BINOP_MINUS,      /**< `-` */
    BINOP_STAR,       /**< `*` */
    BINOP_SLASH,      /**< `/` */
    BINOP_MOD,        /**< `%` */
    BINOP_INVALID,    /**< Not a binary operator. */
} BinaryOp;

/** @brief Assignment operators. */
typedef enum {
    ASSOP_ASSIGN,     /**< `=` */
    ASSOP_ADD_ASSIGN, /**< `+=` */
    ASSOP_SUB_ASSIGN, /**< `-=` */
    ASSOP_INVALID,    /**< Not an assignment operator. */
} AssignOp;

/** @brief Unary operators. */
typedef enum {
    UNAOP_MINUS,    /**< Prefix negation `-x`. */
    UNAOP_POST_INC, /**< Postfix `x++`. */
    UNAOP_POST_DEC, /**< Postfix `x--`. */
} UnaryOp;

/** @brief Built-in base types. */
typedef enum {
    TYPE_INT,    /**< `int` */
    TYPE_CHAR,   /**< `char` */
    TYPE_SHORT,  /**< `short` */
    TYPE_LONG,   /**< `long` */
    TYPE_FLOAT,  /**< `float` */
    TYPE_DOUBLE, /**< `double` */
    TYPE_VOID,   /**< `void` */
} BaseType;

/** @brief A data type: base type plus signedness. */
typedef struct {
    BaseType base;    /**< Base type. */
    bool is_unsigned; /**< True if declared `unsigned`. */
} DataType;

/** @brief AST node, see struct ASTNode. */
typedef struct ASTNode ASTNode;

/** @brief Growable vector of node pointers, used while parsing lists. */
VEC_DEFINE(ASTNode *, ASTNodeVec)

/** @brief Array indexing: `base[index]`. */
typedef struct {
    ASTNode *base;  /**< Indexed identifier. */
    ASTNode *index; /**< Index expression. */
} IndexExpr;

/** @brief Function call: `callee(args...)`. */
typedef struct {
    ASTNode *callee; /**< Identifier of the called function. */
    ASTNode **args;  /**< Arena array, NULL when argc == 0. */
    size_t argc;     /**< Number of arguments. */
} CallExpr;

/** @brief Unary operation. */
typedef struct {
    UnaryOp op;       /**< Operator. */
    ASTNode *operand; /**< Operand. */
} Unary;

/** @brief Binary operation: `lhs op rhs`. */
typedef struct {
    ASTNode *lhs; /**< Left operand. */
    ASTNode *rhs; /**< Right operand. */
    BinaryOp op;  /**< Operator. */
} Binary;

/** @brief Assignment: `target op value`. */
typedef struct {
    ASTNode *target; /**< Identifier or index expression assigned to. */
    ASTNode *value;  /**< Assigned expression. */
    AssignOp op;     /**< Operator. */
} Assign;

/** @brief `return` statement. */
typedef struct {
    ASTNode *expr; /**< Returned expression, NULL for `return;`. */
} Ret;

/** @brief Variable or array declaration. */
typedef struct {
    DataType type;      /**< Declared type. */
    char *id;           /**< Declared name. */
    ASTNode *init_expr; /**< Initializer, or NULL. */
    size_t arr_len;     /**< Array length, 0 if not an array. */
} Decl;

/** @brief `if` statement. */
typedef struct {
    ASTNode *condition;   /**< Condition. */
    ASTNode *then_branch; /**< Statement run if true. */
    ASTNode *else_branch; /**< `else` statement, or NULL. */
} IfStmt;

/** @brief Brace-enclosed block. */
typedef struct {
    ASTNode **stmts; /**< Statements and declarations, NULL if empty. */
    size_t n_stmts;  /**< Number of items. */
} Block;

/** @brief Whole translation unit. */
typedef struct {
    ASTNode **items; /**< Functions and global declarations. */
    size_t n_items;  /**< Number of items. */
} Program;

/** @brief `for` loop. */
typedef struct {
    ASTNode *init; /**< Declaration or expression, or NULL. */
    ASTNode *cond; /**< Condition, or NULL. */
    ASTNode *step; /**< Step expression, or NULL. */
    ASTNode *body; /**< Loop body. */
} ForStmt;

/** @brief `while` loop. */
typedef struct {
    ASTNode *cond; /**< Condition. */
    ASTNode *body; /**< Loop body. */
} WhileStmt;

/** @brief `do ... while` loop. */
typedef struct {
    ASTNode *body; /**< Loop body. */
    ASTNode *cond; /**< Condition, checked after the body. */
} DoWhileStmt;

/** @brief Function parameter. */
typedef struct {
    // TODO: add a field to check if an argument is an array
    // bool is_arr;
    DataType type; /**< Parameter type. */
    char *id;      /**< Parameter name. */
    bool is_arr;
} Param;

/** @brief Function definition. */
typedef struct {
    DataType ret_type; /**< Return type. */
    char *id;          /**< Function name. */
    ASTNode **params;  /**< ::NODE_PARAM nodes, NULL if none. */
    size_t n_params;   /**< Number of parameters. */
    ASTNode *body;     /**< ::NODE_BLOCK node. */
} FnDecl;

/** @brief A node of the syntax tree. */
struct ASTNode {
    NodeKind kind; /**< Node kind. */
    int line;      /**< Source line. */
    int col;       /**< Source column. */
    /** @brief Payload, selected by #kind. */
    union {
        // primary
        long i_lit;   /**< Integer literal value. */
        double f_lit; /**< Float and double literals. */
        char c_lit;   /**< Character literal value. */
        char *id;     /**< Identifier name. */

        Unary unary;               /**< ::NODE_UNARY */
        Binary binary;             /**< ::NODE_BINARY */
        Assign assign;             /**< ::NODE_ASSIGN */
        IndexExpr index;           /**< ::NODE_INDEX */
        CallExpr call;             /**< ::NODE_CALL */
        Ret ret;                   /**< ::NODE_RET */
        Decl decl;                 /**< ::NODE_DECL */
        Block block;               /**< ::NODE_BLOCK */
        IfStmt if_stmt;            /**< ::NODE_IF */
        ForStmt for_stmt;          /**< ::NODE_FOR */
        WhileStmt while_stmt;      /**< ::NODE_WHILE */
        DoWhileStmt do_while_stmt; /**< ::NODE_DO_WHILE */

        Param param; /**< ::NODE_PARAM */
        FnDecl fn;   /**< ::NODE_FUNCTION */

        Program program; /**< ::NODE_PROGRAM */
    } data;
};

/** @brief A parsed tree and the memory that backs it. */
typedef struct {
    ASTNode *root;   /**< ::NODE_PROGRAM node. */
    Arena ast_arena; /**< Owns every node, array and string. */
} AST;

/**
 * @brief Parses the parser's tokens into a new AST.
 *
 * Errors found in the source are reported on stderr.
 *
 * @param p Initialized parser.
 * @return The new AST, to be freed with AST_deinit(), or NULL on failure.
 */
AST *AST_parse(Parser *p);

/**
 * @brief Prints the tree in an indented, human-readable form.
 *
 * @param ast Tree to print. NULL prints `(empty AST)`.
 * @param out Destination stream.
 */
void AST_print(const AST *ast, FILE *out);

/**
 * @brief Frees the tree and sets the caller's pointer to NULL.
 *
 * @param ast Address of the AST pointer. NULL or `*ast == NULL` is ignored.
 */
void AST_deinit(AST **ast);

#endif
