#include "ast.h"
#include "../parser/parser.h"

#define ARENA_IMPLEMENTATION
#include "../utils/arena.h"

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
static ASTNode *ASTNode_parse_primary(Parser *p);

static AssignOp *ASTNode_parse_assign_op(Parser *p);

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
