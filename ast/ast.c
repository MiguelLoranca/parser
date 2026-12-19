#include "ast.h"

#include "../parser/parser.h"
#include "../utils/arena.h"
#include "lexer/token.h"

#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static ASTNode *ASTNode_parse_return(Parser *p);
static ASTNode *ASTNode_parse_expr(Parser *p);
static ASTNode *ASTNode_parse_binary(Parser *p);
static ASTNode *ASTNode_parse_unary(Parser *p);
static ASTNode *ASTNode_parse_primary(Parser *p);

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

    return node;
}

static bool _node_is_left_value(const ASTNode *n)
{
    return n->kind == NODE_ID || n->kind == NODE_INDEX;
}

static bool _assign_op_from_token(const TokenType type, AssignOp *op)
{
    switch (type) {
    case TOK_ASSIGN:
        *op = ASSOP_ASSIGN;
        return true;

    case TOK_ADD_ASSIGN:
        *op = ASSOP_ADD_ASSIGN;
        return true;

    case TOK_SUB_ASSIGN:
        *op = ASSOP_SUB_ASSIGN;
        return true;

    default:
        return false;
    }
}

static bool _binary_op_precedence_table(const TokenType type, BinaryOp *op,
                                        int *prec)
{
    switch (type) {
    case TOK_EQ:
        *op = BINOP_EQ;
        *prec = 1;
        return true;

    case TOK_NOT_EQ:
        *op = BINOP_NOT_EQ;
        *prec = 1;
        return true;

    case TOK_LESS:
        *op = BINOP_LESS;
        *prec = 2;
        return true;

    case TOK_GREATER:
        *op = BINOP_GREATER;
        *prec = 2;
        return true;

    case TOK_LESS_EQ:
        *op = BINOP_LESS_EQ;
        *prec = 2;
        return true;

    case TOK_GREATER_EQ:
        *op = BINOP_GREATER_EQ;
        *prec = 2;
        return true;

    case TOK_PLUS:
        *op = BINOP_PLUS;
        *prec = 3;
        return true;

    case TOK_MINUS:
        *op = BINOP_MINUS;
        *prec = 3;
        return true;

    case TOK_STAR:
        *op = BINOP_STAR;
        *prec = 4;
        return true;

    case TOK_SLASH:
        *op = BINOP_SLASH;
        *prec = 4;
        return true;

    default:
        return false;
    }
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

    ASTNode *expr = NULL;
    if (!Parser_check(p, TOK_SEMICOLON)) {
        expr = ASTNode_parse_expr(p);
        if (!expr) {
            return NULL;
        }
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

    const Token *t = Parser_peek(p);
    AssignOp op = { 0 };

    if (!t || !_assign_op_from_token(t->type, &op)) {
        return lhs;
    }

    if (!_node_is_left_value(lhs)) {
        fprintf(stderr, "%d: %d: left side of assignment is not assignable\n",
                lhs->line, lhs->col);
        return NULL;
    }
    Parser_advance(p);

    ASTNode *rhs = ASTNode_parse_expr(p);
    if (!rhs) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_ASSIGN, t);
    if (!node) {
        return NULL;
    }

    node->data.assign.target = lhs;
    node->data.assign.value = rhs;
    node->data.assign.op = op;

    return node;
}

static ASTNode *_parse_binary_prec(Parser *p, int min_prec)
{
    if (!p) {
        return NULL;
    }

    ASTNode *lhs = ASTNode_parse_unary(p);
    if (!lhs) {
        return NULL;
    }

    for (;;) {
        const Token *t = Parser_peek(p);

        BinaryOp op = { 0 };
        int prec = 1;

        if (!t || !_binary_op_precedence_table(t->type, &op, &prec) ||
            prec < min_prec) {
            break;
        }
        Parser_advance(p);

        ASTNode *rhs = _parse_binary_prec(p, prec + 1);
        if (!rhs) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_BINARY, t);
        if (!node) {
            return NULL;
        }

        node->data.binary.lhs = lhs;
        node->data.binary.rhs = rhs;
        node->data.binary.op = op;

        lhs = node;
    }

    return lhs;
}

static ASTNode *ASTNode_parse_binary(Parser *p)
{
    if (!p) {
        return NULL;
    }

    return _parse_binary_prec(p, 1);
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

    ASTNode *primary = ASTNode_parse_primary(p);
    if (!primary) {
        return NULL;
    }

    if (Parser_check(p, TOK_INCREMENT) || Parser_check(p, TOK_DECREMENT)) {
        const Token *op = Parser_advance(p);
        if (!op) {
            return NULL;
        }

        if (!_node_is_left_value(primary)) {
            fprintf(stderr, "%d: %d: operand of ++/-- is not assignable\n",
                    op->line, op->col);
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_UNARY, op);
        if (!node) {
            return NULL;
        }

        UnaryOp sign = 0;
        if (op->type == TOK_INCREMENT) {
            sign = UNAOP_POST_INC;
        } else {
            sign = UNAOP_POST_DEC;
        }

        node->data.unary.op = sign;
        node->data.unary.operand = primary;

        return node;
    }

    return primary;
}

static bool ASTNode_parse_args(Parser *p, ASTNode ***out, size_t *out_n)
{
    ASTNodeVec v;
    ASTNodeVec_init(&v);
    ASTNode **arr = NULL;

    if (!Parser_check(p, TOK_RPAREN)) {
        do {
            ASTNode *arg = ASTNode_parse_expr(p);
            if (!arg || !ASTNodeVec_push(&v, arg)) {
                goto fail;
            }

        } while (Parser_match(p, TOK_COMMA));
    }

    if (v.len > 0) {
        arr = arena_array(p->a, ASTNode *, v.len);
        if (!arr) {
            goto fail;
        }

        memcpy(arr, v.data, v.len * sizeof *arr);
    }

    *out = arr;
    *out_n = v.len;
    ASTNodeVec_deinit(&v);

    return true;

fail:
    ASTNodeVec_deinit(&v);
    return false;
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

    if (Parser_match(p, TOK_LPAREN)) {
        ASTNode *expr = ASTNode_parse_expr(p);
        if (!expr) {
            return NULL;
        }

        if (!Parser_expect(p, TOK_RPAREN)) {
            return NULL;
        }

        return expr;
    }

    if (t->type == TOK_IDENTIFIER) {
        Parser_advance(p);

        ASTNode *id = ASTNode_new(p, NODE_ID, t);
        if (!id) {
            return NULL;
        }

        id->data.id = arena_strdup(p->a, t->lexeme);
        if (!id->data.id) {
            return NULL;
        }

        if (Parser_match(p, TOK_LBRACKET)) {
            ASTNode *index = ASTNode_parse_expr(p);
            if (!index) {
                return NULL;
            }

            if (!Parser_expect(p, TOK_RBRACKET)) {
                return NULL;
            }

            ASTNode *node = ASTNode_new(p, NODE_INDEX, t);
            if (!node) {
                return NULL;
            }

            node->data.index.index = index;
            node->data.index.base = id;

            return node;
        }

        if (Parser_match(p, TOK_LPAREN)) {
            ASTNode **args = NULL;
            size_t argc = 0;

            if (!ASTNode_parse_args(p, &args, &argc)) {
                return NULL;
            }

            if (!Parser_expect(p, TOK_RPAREN)) {
                return NULL;
            }

            ASTNode *node = ASTNode_new(p, NODE_CALL, t);
            if (!node) {
                return NULL;
            }

            node->data.call.callee = id;
            node->data.call.args = args;
            node->data.call.argc = argc;

            return node;
        }

        return id;
    }

    fprintf(stderr, "%d: %d: Unexpected token in expression\n", t->line,
            t->col);
    return NULL;
}

// printing helpers
static const char *binary_op_to_str(BinaryOp op)
{
    switch (op) {
    case BINOP_EQ:
        return "==";
    case BINOP_NOT_EQ:
        return "!=";
    case BINOP_GREATER:
        return ">";
    case BINOP_LESS:
        return "<";
    case BINOP_GREATER_EQ:
        return ">=";
    case BINOP_LESS_EQ:
        return "<=";
    case BINOP_PLUS:
        return "+";
    case BINOP_MINUS:
        return "-";
    case BINOP_STAR:
        return "*";
    case BINOP_SLASH:
        return "/";
    case BINOP_INVALID:
        break;
    }
    return "?";
}

static const char *assign_op_to_str(AssignOp op)
{
    switch (op) {
    case ASSOP_ASSIGN:
        return "=";
    case ASSOP_ADD_ASSIGN:
        return "+=";
    case ASSOP_SUB_ASSIGN:
        return "-=";
    case ASSOP_INVALID:
        break;
    }
    return "?";
}

static const char *unary_op_to_str(UnaryOp op)
{
    switch (op) {
    case UNAOP_MINUS:
        return "-";
    case UNAOP_POST_INC:
        return "post++";
    case UNAOP_POST_DEC:
        return "post--";
    }
    return "?";
}

static void print_node(const ASTNode *n, const char *label, FILE *out,
                       const char *prefix, bool is_last);

/* The text describing one node, without its children. */
static void print_header(const ASTNode *n, FILE *out)
{
    switch (n->kind) {
    case NODE_INT:
        fprintf(out, "Int(%d)", n->data.literal);
        break;
    case NODE_ID:
        fprintf(out, "Id(%s)", n->data.id);
        break;
    case NODE_UNARY:
        fprintf(out, "Unary(%s)", unary_op_to_str(n->data.unary.op));
        break;
    case NODE_BINARY:
        fprintf(out, "Binary(%s)", binary_op_to_str(n->data.binary.op));
        break;
    case NODE_ASSIGN:
        fprintf(out, "Assign(%s)", assign_op_to_str(n->data.assign.op));
        break;
    case NODE_RET:
        fputs("Return", out);
        break;
    case NODE_CALL:
        fputs("Call", out);
        break;
    case NODE_INDEX:
        fputs("Index", out);
        break;
    }
    fprintf(out, "  @%d:%d", n->line, n->col);
}

static void print_children(const ASTNode *n, FILE *out, const char *prefix)
{
    switch (n->kind) {
    case NODE_INT:
    case NODE_ID:
        break;

    case NODE_UNARY:
        print_node(n->data.unary.operand, NULL, out, prefix, true);
        break;

    case NODE_BINARY:
        print_node(n->data.binary.lhs, "lhs", out, prefix, false);
        print_node(n->data.binary.rhs, "rhs", out, prefix, true);
        break;

    case NODE_ASSIGN:
        print_node(n->data.assign.target, "target", out, prefix, false);
        print_node(n->data.assign.value, "value", out, prefix, true);
        break;

    case NODE_RET:
        if (n->data.ret.expr) { // NULL for a bare "return;"
            print_node(n->data.ret.expr, NULL, out, prefix, true);
        }
        break;

    case NODE_INDEX:
        print_node(n->data.index.base, "base", out, prefix, false);
        print_node(n->data.index.index, "index", out, prefix, true);
        break;

    case NODE_CALL: {
        const CallExpr *c = &n->data.call;
        print_node(c->callee, "callee", out, prefix, c->argc == 0);
        for (size_t i = 0; i < c->argc; i++) {
            char label[32];
            snprintf(label, sizeof label, "arg %zu", i);
            print_node(c->args[i], label, out, prefix, i == c->argc - 1);
        }
        break;
    }
    }
}

/* prefix is the indentation inherited from the ancestors' lines. */
static void print_node(const ASTNode *n, const char *label, FILE *out,
                       const char *prefix, bool is_last)
{
    if (!n) {
        return;
    }

    fprintf(out, "%s%s", prefix, is_last ? "└── " : "├── ");
    if (label) {
        fprintf(out, "%s: ", label);
    }
    print_header(n, out);
    fputc('\n', out);

    // children continue the vertical line only if more siblings follow
    char child_prefix[512];
    snprintf(child_prefix, sizeof child_prefix, "%s%s", prefix,
             is_last ? "    " : "│   ");
    print_children(n, out, child_prefix);
}

void AST_print(const AST *ast, FILE *out)
{
    if (!ast || !ast->root) {
        fputs("(empty AST)\n", out);
        return;
    }

    print_header(ast->root, out); // the root has no connector
    fputc('\n', out);
    print_children(ast->root, out, "");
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
    ast->root = ASTNode_parse_return(p);

    if (!ast->root) {
        fprintf(stderr, "Error: could not parse\n");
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
