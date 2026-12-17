#include "ast.h"
#include "../parser/parser.h"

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

static ASTNode *ASTNode_parse_return(Parser *p);

static ASTNode *ASTNode_parse_expr(Parser *p);
static ASTNode *ASTNode_parse_binary(Parser *p);
static ASTNode *ASTNode_parse_unary(Parser *p);
static ASTNode *ASTNode_parse_primary(Parser *p);

static AssignOp *ASTNode_parse_assign_op(Parser *p);

AST *ast_parse(TokenArr *tokens);
void ast_deinit(AST **ast);
