#include "ast.h"

#include "../parser/parser.h"
#include "../utils/arena.h"
#include "genccontainer_vector.h"
#include "lexer/token.h"

#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

VEC_DEFINE(ASTNode *, ASTNodeVec)

static ASTNode *ASTNode_parse_return(Parser *p);
static ASTNode *ASTNode_parse_expr(Parser *p);
static ASTNode *ASTNode_parse_binary(Parser *p);
static ASTNode *ASTNode_parse_unary(Parser *p);
static ASTNode *ASTNode_parse_primary(Parser *p);
static AssignOp ASTNode_parse_assign_op(Parser *p);

static ASTNode *ASTNode_new(Parser *p, NodeKind kind, const Token *t)
{
    if (!p || !t) {
        return NULL;
    }

    ASTNode *node = arena_new(p->a, ASTNode);
    if (!node) {
        return NULL;
    }

    memset(node, 0, sizeof *node);
    node->kind = kind;
    node->line = t->line;
    node->col = t->col;

    return 0;
}

static ASTNode *ASTNode_parse_return(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *kw = Parser_expect(p, TOK_KW_RETURN);
    if (!kw) {
        return NULL;
    }

    ASTNode *expr = ASTNode_parse_expr(p);
    if (!expr) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_RET, kw);
    if (!node) {
        return NULL;
    }

    node->data.ret.expr = expr;

    return node;
}

static ASTNode *ASTNode_parse_expr(Parser *p)
{
    if (!p) {
        return NULL;
    }

    ASTNode *lhs = ASTNode_parse_binary(p);
    if (!lhs) {
        return NULL;
    }

    while (Parser_check(p, TOK_PLUS) || Parser_check(p, TOK_MINUS) ||
           Parser_check(p, TOK_EQ)) {
        const Token *op = Parser_advance(p);

        ASTNode *rhs = ASTNode_parse_binary(p);
        if (!rhs) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_BINARY, op);
        if (!node) {
            return NULL;
        }

        node->data.binary.op = op->type == TOK_PLUS ? BINOP_PLUS : BINOP_MINUS;
        node->data.binary.lhs = lhs;
        node->data.binary.rhs = rhs;
        lhs = node;
    }

    return lhs;
}

static BinaryOp _toktype_to_binop(const TokenType t)
{
    switch (t) {
    case (TOK_EQ):
        return BINOP_EQ;
        break;

    case (TOK_NOT_EQ):
        return BINOP_NOT_EQ;
        break;

    case (TOK_GREATER):
        return BINOP_GREATER;
        break;

    case (TOK_LESS):
        return BINOP_LESS;
        break;

    case (TOK_GREATER_EQ):
        return BINOP_GREATER_EQ;
        break;

    case (TOK_LESS_EQ):
        return BINOP_LESS_EQ;
        break;

    case (TOK_PLUS):
        return BINOP_PLUS;
        break;

    case (TOK_MINUS):
        return BINOP_MINUS;
        break;

    case (TOK_STAR):
        return BINOP_STAR;
        break;

    case (TOK_SLASH):
        return BINOP_SLASH;
        break;

    default:
        return BINOP_INVALID;
    }
}

static ASTNode *ASTNode_parse_binary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    ASTNode *lhs = ASTNode_parse_unary(p);
    if (!lhs) {
        return NULL;
    }

    while (Parser_check(p, TOK_EQ) || Parser_check(p, TOK_NOT_EQ) ||
           Parser_check(p, TOK_GREATER) || Parser_check(p, TOK_LESS) ||
           Parser_check(p, TOK_GREATER_EQ) || Parser_check(p, TOK_LESS_EQ) ||
           Parser_check(p, TOK_PLUS) || Parser_check(p, TOK_MINUS) ||
           Parser_check(p, TOK_STAR) || Parser_check(p, TOK_SLASH)) {
        const Token *op = Parser_advance(p);

        ASTNode *rhs = ASTNode_parse_unary(p);
        if (!rhs) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_BINARY, op);
        if (!node) {
            return NULL;
        }

        node->data.binary.op = _toktype_to_binop(op->type);
        node->data.binary.lhs = lhs;
        node->data.binary.rhs = rhs;
        lhs = node;
    }

    return lhs;
}

static ASTNode *ASTNode_parse_unary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    if (Parser_check(p, TOK_MINUS)) {
        const Token *op = Parser_advance(p);
        if (!op) {
            return NULL;
        }

        ASTNode *operand = ASTNode_parse_unary(p);
        if (!operand) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_UNARY, op);
        if (!node) {
            return NULL;
        }

        node->data.unary.op = UNAOP_MINUS;
        node->data.unary.operand = operand;

        return node;
    }

    return ASTNode_parse_primary(p);
}

static ASTNode *ASTNode_parse_primary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        fprintf(stderr, "parse error: unexpected end of input\n");
        return NULL;
    }

    if (t->type == TOK_INTEGER) {
        Parser_advance(p);

        errno = 0;
        char *end = NULL;
        long v = strtol(t->lexeme, &end, 10);
        if (errno == ERANGE || v > INT_MAX || v < INT_MIN || *end != '\0') {
            fprintf(stderr, "%d:%d: invalid integer literal\n", t->line,
                    t->col);
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_INT, t);
        if (!node) {
            return NULL;
        }

        node->data.literal = (int)v;
        return node;
    }

    if (t->type == TOK_IDENTIFIER) {
        ASTNode *node = ASTNode_new(p, NODE_ID, t);
        if (!node) {
            return NULL;
        }

        node->data.id = arena_strdup(p->a, t->lexeme);
        if (!node->data.id) {
            return NULL;
        }

        return node;
    }

    if (Parser_match(p, TOK_LPAREN)) {
        ASTNode *expr = ASTNode_parse_expr(p);
        if (!expr) {
            return NULL;
        }

        if (!Parser_match(p, TOK_RPAREN)) {
            return NULL;
        }

        return expr;
    }

    return NULL;
}

static AssignOp ASTNode_parse_assign_op(Parser *p)
{
    if (!p) {
        return 0;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        return 0;
    }

    Parser_advance(p);

    switch (t->type) {
    case (TOK_ASSIGN):
        return ASSOP_ASSIGN;
        break;

    case (TOK_ADD_ASSIGN):
        return ASSOP_ADD_ASSIGN;
        break;

    case (TOK_SUB_ASSIGN):
        return ASSOP_SUB_ASSIGN;
        break;

    default:
        return ASSOP_INVALID;
    }
}

AST *AST_parse(Parser *p)
{
    if (!p) {
        return NULL;
    }

    AST *ast = calloc(1, sizeof *ast);
    if (!ast) {
        return NULL;
    }

    // making the parser arena pointer point to the ast arena
    p->a = &ast->ast_arena;
    ast->root = ASTNode_parse_binary(p);

    if (!ast->root) {
        AST_deinit(&ast);
        return NULL;
    }

    return ast;
}

void AST_deinit(AST **ast)
{
    if (!ast || !*ast) {
        return;
    }

    arena_free(&(*ast)->ast_arena);
    free(*ast);

    *ast = NULL;
}
