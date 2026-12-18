#include "ast.h"
#include <string.h>
#include "../parser/parser.h"

#include "../utils/arena.h"
#include "lexer/token.h"

// ================================================================
//                          helpers
// ================================================================

/*
 * Initialices a ASTNode object, sets the fields:
 * kind, line, col off of the token.
 * data and kind are zero initialized and must be
 * initialized accordingly to each parse function
 */
static ASTNode *ASTNode_init(const Parser *p)
{
    ASTNode *node = arena_new(p->a, ASTNode);
    if (!node) {
        return NULL;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        return NULL;
    }

    node->line = t->line;
    node->col = t->col;
    node->kind = 0;
    node->data; // how to zero initialize an union ?

    return node;
}

static ASTNode *ASTNode_parse_return(Parser *p);
static ASTNode *ASTNode_parse_expr(Parser *p);
static ASTNode *ASTNode_parse_binary(Parser *p);
static ASTNode *ASTNode_parse_unary(Parser *p);
static ASTNode *ASTNode_parse_primary(Parser *p);
static AssignOp ASTNode_parse_assign_op(Parser *p);

static ASTNode *ASTNode_parse_return(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_expect(p, TOK_KW_RETURN);
    if (!t) {
        return NULL;
    }

    ASTNode *expr = ASTNode_parse_expr(p);
    if (!expr) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    ASTNode *node = arena_new(p->a, ASTNode);
    if (!node) {
        return NULL;
    }

    node->line = t->line;
    node->col = t->col;
    node->kind = NODE_INT;
    node->data.ret.expr = expr;

    return node;
}

static ASTNode *ASTNode_parse_expr(Parser *p)
{
    if (!p) {
        return NULL;
    }

    ASTNode *node = ASTNode_init(p);
    if (!node) {
        return NULL;
    }

    ASTNode *lhs = ASTNode_parse_binary(p);
    if (!lhs) {
        return NULL;
    }

    Parser_advance(p);

    node->kind = 0; // what do i put here, theres no expr token
    node->data.binary.lhs = lhs;

    const Token *t = Parser_advance(p);
    if (!t) {
        return node;
    }

    if (t->type == TOK_PLUS || t->type == TOK_MINUS || t->type == TOK_STAR ||
        t->type == TOK_SLASH) {
        ASTNode *rhs = ASTNode_parse_unary(p);
        if (!rhs) {
            node->data.binary.rhs = NULL;
        }

        node->data.binary.rhs = rhs;
    }

    return node;
}

static ASTNode *ASTNode_parse_binary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    ASTNode *node = ASTNode_init(p);
    if (!node) {
        return NULL;
    }

    ASTNode *unary = ASTNode_parse_unary(p);
    if (!unary) {
        return NULL;
    }

    Parser_advance(p);

    // no binary token
    node->data.unary.operand = unary;

    return node;
}

static ASTNode *ASTNode_parse_unary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    ASTNode *node = ASTNode_init(p);
    if (!node) {
        return NULL;
    }

    if (Parser_check(p, TOK_MINUS)) {
        return node;
    }

    ASTNode *primary = ASTNode_parse_primary(p);
    if (!primary) {
        return NULL;
    }

    return node;
}

static ASTNode *ASTNode_parse_primary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_peek(p);

    if (!t) {
        return NULL;
    }

    ASTNode *node = arena_new(p->a, ASTNode);
    if (!node) {
        return NULL;
    }

    if (t->type == TOK_INTEGER) {
        node->line = t->line;
        node->col = t->col;
        node->kind = NODE_INT;
        node->data.literal = 0; // do i have to stoi(t->lexeme) ?
        Parser_advance(p);
    } else if (t->type == TOK_IDENTIFIER) {
        node->line = t->line;
        node->col = t->col;
        node->kind = NODE_ID;
        memcpy(node->data.id, t->lexeme, sizeof t->lexeme);
        Parser_advance(p);
    } else if (Parser_expect(p, TOK_LPAREN)) {
        ASTNode *expr = ASTNode_parse_expr(p);
        if (!expr) {
            return NULL;
        }

        node->line = t->line;
        node->col = t->col;
        node->kind = NODE_INT;
        // node->data = expr; theres also no expr token
    }

    return node;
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
        return 0;
    }
}

// function must set p->a with the address of the ast arena
AST *ast_parse(Parser *p);

void ast_deinit(AST **ast)
{
    if (!ast || !*ast) {
        return;
    }

    arena_free(&(*ast)->ast_arena);
    free(*ast);

    *ast = NULL;
}
