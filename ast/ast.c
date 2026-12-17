#include "ast.h"

#define ARENA_IMPLEMNTATION

// ================================================================
//                          helpers
// ================================================================

/*
 * Initialices a ASTNode object, sets the fields:
 * kind, line, col off of the token.
 * data is zero initialized and munt be
 * initialized accordingly to each parse function
 */
static ASTNode *ASTNode_init(Parser *p);

static ASTNode *ASTNode_parse_return();

static ASTNode *ASTNode_parse_expr();
static ASTNode *ASTNode_parse_binary();
static ASTNode *ASTNode_parse_unary();
static ASTNode *ASTNode_parse_primary();

static AssignOp *ASTNode_parse_assign_op();

AST *ast_parse(TokenArr *tokens);
void ast_deinit(AST **ast);
