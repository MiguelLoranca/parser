#include "ast.h"
#include "../parser/parser.h"

#include "../utils/arena.h"
#include "lexer/token.h"

// ================================================================
//                          helpers
// ================================================================

/*
 * Initialices a ASTNode object, sets the fields:
 * kind, line, col off of the token.
 * data is zero initialized and munt be
 * initialized accordingly to each parse function
 */
// TODO: Parser *p might have to be const
static ASTNode *ASTNode_init(Parser *p);

static ASTNode *ASTNode_parse_return(Parser *p);

static ASTNode *ASTNode_parse_expr(Parser *p);
static ASTNode *ASTNode_parse_binary(Parser *p);
static ASTNode *ASTNode_parse_unary(Parser *p);

static ASTNode *ASTNode_parse_primary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        return NULL;
    }

    ASTNode *new_node = arena_new(p->a, ASTNode);
    if (!new_node) {
        return NULL;
    }

    new_node->line = t->line;
    new_node->col = t->col;

    if (Parser_peek_ahead(p, 1)->type == TOK_INTEGER) {
        new_node->kind = NODE_INT;
    }

    // else if (Parser_peek_ahead(p, 1)->type == TOK_IDENTIFIER) {
    //     new_node->kind = NODE_
    // }

    return new_node;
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
    //
    // ASTNode *new_node = arena_new(p->a, ASTNode);
    // if (!new_node) {
    //     return NULL;
    // }
    //
    // new_node->col = t->col;
    // new_node->line = t->line;
    //
    // // NODE_INT,
    // // NODE_ID,
    // // NODE_UNARY,
    // // NODE_BINARY,
    // // NODE_ASSIGN,
    // // NODE_RET,
    // new_node->kind = NODE_ASSIGN;
    // new_node->data = { 0 };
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
