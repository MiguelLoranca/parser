#include "parser/ast.h"

#include "parser/parser.h"
#include "utils/arena.h"
#include "lexer/token.h"
#include "parser/token_convert.h"
#include "parser/parser_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ASTNode *ASTNode_parse_program(Parser *p);

static ASTNode *ASTNode_parse_function(Parser *p);

static ASTNode *ASTNode_parse_declaration(Parser *p);

static ASTNode *ASTNode_parse_block(Parser *p);
static ASTNode *ASTNode_parse_statement(Parser *p);

static ASTNode *ASTNode_parse_ifstmt(Parser *p);
static ASTNode *ASTNode_parse_for(Parser *p);
static ASTNode *ASTNode_parse_while(Parser *p);
static ASTNode *ASTNode_parse_do_while(Parser *p);
static ASTNode *ASTNode_parse_loop_body(Parser *p);
static ASTNode *ASTNode_parse_jump(Parser *p, NodeKind kind);
static ASTNode *ASTNode_parse_expr_stmt(Parser *p);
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

static ASTNode *ASTNode_parse_param(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *tok = Parser_peek(p);
    if (!tok) {
        return NULL;
    }

    DataType type;
    if (!parse_type(p, &type) || type.base == TYPE_VOID) {
        fprintf(stderr, "[ %d:%d ] expected a type in a parameter list\n",
                tok->line, tok->col);
        return NULL;
    }

    const Token *tok_id = Parser_expect(p, TOK_IDENTIFIER);
    if (!tok_id) {
        return NULL;
    }

    bool is_arr = false;
    if (Parser_match(p, TOK_LBRACKET)) {
        if (!Parser_expect(p, TOK_RBRACKET)) {
            return NULL;
        }

        is_arr = true;
    }

    ASTNode *node = ASTNode_new(p, NODE_PARAM, tok);
    if (!node) {
        return NULL;
    }

    node->data.param.type = type;
    node->data.param.is_arr = is_arr;
    node->data.param.id = arena_strdup(p->a, tok_id->lexeme);
    if (!node->data.param.id) {
        return NULL;
    }

    return node;
}

static bool parse_params(Parser *p, ASTNode ***params, size_t *n_params)
{
    *params = NULL;
    *n_params = 0;

    if (Parser_check(p, TOK_RPAREN)) {
        return true;
    }

    if (Parser_check(p, TOK_KW_VOID)) {
        Parser_advance(p);
        return true;
    }

    ASTNodeVec v;
    ASTNodeVec_init(&v);

    do {
        ASTNode *param = ASTNode_parse_param(p);
        if (!param || !ASTNodeVec_push(&v, param)) {
            goto fail;
        }
    } while (Parser_match(p, TOK_COMMA));

    ASTNode **arr = arena_array(p->a, ASTNode *, v.len);
    if (!arr) {
        goto fail;
    }
    memcpy(arr, v.data, v.len * sizeof *arr);

    *params = arr;
    *n_params = v.len;

    ASTNodeVec_deinit(&v);
    return true;

fail:
    ASTNodeVec_deinit(&v);
    return false;
}

static bool is_function_start(const Parser *p)
{
    DataType unused;
    size_t len = scan_type(p, 0, &unused);
    const Token *id = Parser_peek_ahead(p, len);
    const Token *lparen = Parser_peek_ahead(p, len + 1);

    return len > 0 && id && lparen && id->type == TOK_IDENTIFIER &&
           lparen->type == TOK_LPAREN;
}

static ASTNode *ASTNode_parse_program(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *start = Parser_peek(p);
    if (!start) {
        return NULL;
    }

    ASTNodeVec v;
    ASTNodeVec_init(&v);

    for (;;) {
        const Token *cur = Parser_peek(p);
        if (!cur || cur->type == TOK_EOF) {
            break;
        }

        ASTNode *item = NULL;
        if (is_function_start(p)) {
            item = ASTNode_parse_function(p);
        } else {
            item = ASTNode_parse_declaration(p);
        }

        if (!item || !ASTNodeVec_push(&v, item)) {
            goto fail;
        }
    }

    ASTNode **items = NULL;
    if (v.len > 0) {
        items = arena_array(p->a, ASTNode *, v.len);
        if (!items) {
            goto fail;
        }

        memcpy(items, v.data, v.len * sizeof *items);
    }

    ASTNode *node = ASTNode_new(p, NODE_PROGRAM, start);
    if (!node) {
        goto fail;
    }

    node->data.program.items = items;
    node->data.program.n_items = v.len;

    ASTNodeVec_deinit(&v);
    return node;

fail:
    ASTNodeVec_deinit(&v);
    return NULL;
}

static ASTNode *ASTNode_parse_function(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        return NULL;
    }

    DataType ret_type;
    if (!parse_type(p, &ret_type)) {
        fprintf(stderr, "[ %d:%d ] expected a declaration or function\n",
                t->line, t->col);
        return NULL;
    }

    const Token *id_tok = Parser_expect(p, TOK_IDENTIFIER);
    if (!id_tok) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_LPAREN)) {
        return NULL;
    }

    ASTNode **params = NULL;
    size_t n_params = 0;

    if (!parse_params(p, &params, &n_params)) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_RPAREN)) {
        return NULL;
    }

    ASTNode *body = ASTNode_parse_block(p);
    if (!body) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_FUNCTION, t);
    if (!node) {
        return NULL;
    }

    node->data.fn.body = body;
    node->data.fn.params = params;
    node->data.fn.n_params = n_params;
    node->data.fn.ret_type = ret_type;

    node->data.fn.id = arena_strdup(p->a, id_tok->lexeme);
    if (!node->data.fn.id) {
        return NULL;
    }

    return node;
}

static ASTNode *ASTNode_parse_declaration(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *kw = Parser_peek(p);
    if (!kw) {
        return NULL;
    }

    DataType type;
    if (!parse_type(p, &type) || type.base == TYPE_VOID) {
        fprintf(stderr, "[ %d:%d ] expected a declaration or function\n",
                kw->line, kw->col);
        return NULL;
    }

    const Token *id = Parser_expect(p, TOK_IDENTIFIER);
    if (!id) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_DECL, id);
    if (!node) {
        return NULL;
    }

    node->data.decl.type = type;
    node->data.decl.id = arena_strdup(p->a, id->lexeme);
    if (!node->data.decl.id) {
        return NULL;
    }

    if (Parser_match(p, TOK_ASSIGN)) {
        ASTNode *expr = ASTNode_parse_expr(p);
        if (!expr) {
            return NULL;
        }

        node->data.decl.init_expr = expr;
    } else if (Parser_match(p, TOK_LBRACKET)) {
        const Token *len_tok = Parser_expect(p, TOK_INTEGER);
        if (!len_tok) {
            return NULL;
        }

        int len;
        if (!int_from_token(len_tok, &len)) {
            return NULL;
        }

        if (len <= 0) {
            fprintf(stderr, "[ %d:%d ] array size must be positive\n",
                    len_tok->line, len_tok->col);
            return NULL;
        }

        node->data.decl.arr_len = len;

        if (!Parser_expect(p, TOK_RBRACKET)) {
            return NULL;
        }
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    return node;
}

static ASTNode *ASTNode_parse_statement(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_peek(p);
    if (!t) {
        return NULL;
    }

    switch (t->type) {
    case TOK_LBRACE:
        return ASTNode_parse_block(p);

    case TOK_KW_RETURN:
        return ASTNode_parse_return(p);

    case TOK_KW_IF:
        return ASTNode_parse_ifstmt(p);

    case TOK_KW_FOR:
        return ASTNode_parse_for(p);

    case TOK_KW_WHILE:
        return ASTNode_parse_while(p);

    case TOK_KW_DO:
        return ASTNode_parse_do_while(p);

    case TOK_KW_BREAK:
        return ASTNode_parse_jump(p, NODE_BREAK);

    case TOK_KW_CONTINUE:
        return ASTNode_parse_jump(p, NODE_CONTINUE);

    default:
        return ASTNode_parse_expr_stmt(p);
    }
}

static ASTNode *ASTNode_parse_loop_body(Parser *p)
{
    p->loop_depth++;
    ASTNode *body = ASTNode_parse_statement(p);
    p->loop_depth--;

    return body;
}

static ASTNode *ASTNode_parse_jump(Parser *p, NodeKind kind)
{
    const Token *kw = Parser_advance(p);
    if (!kw) {
        return NULL;
    }

    if (p->loop_depth == 0) {
        fprintf(stderr, "[ %d:%d ] %s outside of a loop\n", kw->line, kw->col,
                kind == NODE_BREAK ? "break" : "continue");
        return NULL;
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    return ASTNode_new(p, kind, kw);
}

static ASTNode *ASTNode_parse_ifstmt(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_expect(p, TOK_KW_IF);
    if (!t) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_LPAREN)) {
        return NULL;
    }

    ASTNode *condition = ASTNode_parse_expr(p);
    if (!condition) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_RPAREN)) {
        return NULL;
    }

    ASTNode *then_branch = ASTNode_parse_statement(p);
    if (!then_branch) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_IF, t);
    if (!node) {
        return NULL;
    }

    if (Parser_match(p, TOK_KW_ELSE)) {
        ASTNode *else_branch = ASTNode_parse_statement(p);
        if (!else_branch) {
            return NULL;
        }

        node->data.if_stmt.else_branch = else_branch;
    }

    node->data.if_stmt.then_branch = then_branch;
    node->data.if_stmt.condition = condition;

    return node;
}

static ASTNode *ASTNode_parse_expr_stmt(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *semi = Parser_peek(p);
    if (!semi) {
        return NULL;
    }

    if (Parser_match(p, TOK_SEMICOLON)) {
        return ASTNode_new(p, NODE_EMPTY, semi);
    }

    ASTNode *expr = ASTNode_parse_expr(p);
    if (!expr) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    return expr;
}

static ASTNode *ASTNode_parse_for_init(Parser *p)
{
    const Token *t = Parser_peek(p);
    if (!t) {
        return NULL;
    }

    DataType unused;
    if (scan_type(p, 0, &unused) > 0) {
        return ASTNode_parse_declaration(p);
    }

    return ASTNode_parse_expr_stmt(p);
}

static ASTNode *ASTNode_parse_for(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_expect(p, TOK_KW_FOR);
    if (!t || !Parser_expect(p, TOK_LPAREN)) {
        return NULL;
    }

    ASTNode *init = NULL;
    if (!Parser_match(p, TOK_SEMICOLON)) {
        init = ASTNode_parse_for_init(p);
        if (!init) {
            return NULL;
        }
    }

    ASTNode *cond = NULL;
    if (!Parser_check(p, TOK_SEMICOLON)) {
        cond = ASTNode_parse_expr(p);
        if (!cond) {
            return NULL;
        }
    }
    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    ASTNode *step = NULL;
    if (!Parser_check(p, TOK_RPAREN)) {
        step = ASTNode_parse_expr(p);
        if (!step) {
            return NULL;
        }
    }
    if (!Parser_expect(p, TOK_RPAREN)) {
        return NULL;
    }

    ASTNode *body = ASTNode_parse_loop_body(p);
    if (!body) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_FOR, t);
    if (!node) {
        return NULL;
    }

    node->data.for_stmt.init = init;
    node->data.for_stmt.cond = cond;
    node->data.for_stmt.step = step;
    node->data.for_stmt.body = body;

    return node;
}

static ASTNode *ASTNode_parse_while(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_expect(p, TOK_KW_WHILE);
    if (!t) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_LPAREN)) {
        return NULL;
    }

    ASTNode *cond = ASTNode_parse_expr(p);
    if (!cond) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_RPAREN)) {
        return NULL;
    }

    ASTNode *body = ASTNode_parse_loop_body(p);
    if (!body) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_WHILE, t);
    if (!node) {
        return NULL;
    }

    node->data.while_stmt.cond = cond;
    node->data.while_stmt.body = body;

    return node;
}

static ASTNode *ASTNode_parse_do_while(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *t = Parser_expect(p, TOK_KW_DO);
    if (!t) {
        return NULL;
    }

    ASTNode *body = ASTNode_parse_loop_body(p);
    if (!body) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_KW_WHILE)) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_LPAREN)) {
        return NULL;
    }

    ASTNode *cond = ASTNode_parse_expr(p);
    if (!cond) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_RPAREN)) {
        return NULL;
    }

    if (!Parser_expect(p, TOK_SEMICOLON)) {
        return NULL;
    }

    ASTNode *node = ASTNode_new(p, NODE_DO_WHILE, t);
    if (!node) {
        return NULL;
    }

    node->data.do_while_stmt.body = body;
    node->data.do_while_stmt.cond = cond;

    return node;
}

static ASTNode *ASTNode_parse_block(Parser *p)
{
    if (!p) {
        return NULL;
    }

    const Token *open = Parser_expect(p, TOK_LBRACE);
    if (!open) {
        return NULL;
    }

    ASTNodeVec v;
    ASTNodeVec_init(&v);

    for (;;) {
        const Token *t = Parser_peek(p);
        if (!t || t->type == TOK_EOF) {
            fprintf(stderr, "[ %d:%d ] unterminated block, expected }\n",
                    open->line, open->col);
            goto fail;
        }

        if (t->type == TOK_RBRACE) {
            break;
        }

        DataType unused;
        ASTNode *item = NULL;

        if (scan_type(p, 0, &unused) > 0) {
            item = ASTNode_parse_declaration(p);
        } else {
            item = ASTNode_parse_statement(p);
        }

        if (!item || !ASTNodeVec_push(&v, item)) {
            goto fail;
        }
    }
    Parser_advance(p);

    ASTNode *node = ASTNode_new(p, NODE_BLOCK, open);
    if (!node) {
        goto fail;
    }

    ASTNode **arr = NULL;
    if (v.len > 0) {
        arr = arena_array(p->a, ASTNode *, v.len);
        if (!arr) {
            goto fail;
        }

        memcpy(arr, v.data, v.len * sizeof *arr);
    }

    node->data.block.stmts = arr;
    node->data.block.n_stmts = v.len;

    ASTNodeVec_deinit(&v);
    return node;

fail:
    ASTNodeVec_deinit(&v);
    return NULL;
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

static bool is_node_left_val(const ASTNode *n)
{
    return n->kind == NODE_ID || n->kind == NODE_INDEX;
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

    if (!t || !assop_from_token(t->type, &op)) {
        return lhs;
    }

    if (!is_node_left_val(lhs)) {
        fprintf(stderr, "[ %d:%d ] left side of assignment is not assignable\n",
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

static ASTNode *_parse_binary_prec(Parser *p, int lowest_prec_allowed)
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
        int cur_prec = 1;

        if (!t || !binop_precedence_climbing(t->type, &op, &cur_prec) ||
            cur_prec < lowest_prec_allowed) {
            break;
        }
        Parser_advance(p);

        ASTNode *rhs = _parse_binary_prec(p, cur_prec + 1);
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

        if (!is_node_left_val(primary)) {
            fprintf(stderr, "[ %d:%d ] operand of ++/-- is not assignable\n",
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

        long lit;
        if (!long_from_token(t, &lit)) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_INT, t);
        if (!node) {
            return NULL;
        }

        node->data.i_lit = lit;
        return node;
    }

    if (t->type == TOK_FLOAT) {
        Parser_advance(p);

        double lit;
        if (!float_from_token(t, &lit)) {
            return NULL;
        }

        ASTNode *node = ASTNode_new(p, NODE_FLOAT, t);
        if (!node) {
            return NULL;
        }

        node->data.f_lit = lit;
        return node;
    }

    if (t->type == TOK_CHAR) {
        Parser_advance(p);

        ASTNode *node = ASTNode_new(p, NODE_CHAR, t);
        if (!node) {
            return NULL;
        }

        // works whether or not the lexeme keeps the quotes (no escapes yet)
        node->data.c_lit = t->lexeme[0] == '\'' ? t->lexeme[1] : t->lexeme[0];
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

    fprintf(stderr, "[ %d:%d ] Unexpected token in expression\n", t->line,
            t->col);
    return NULL;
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

    // saving a reference to the arena in the ast
    p->a = &ast->ast_arena;
    p->loop_depth = 0;

    ast->root = ASTNode_parse_program(p);
    if (!ast->root) {
        AST_deinit(&ast);
        return NULL;
    }

    if (!Parser_check(p, TOK_EOF)) {
        const Token *t = Parser_peek(p);
        fprintf(stderr, "[ %d:%d ] unexpected token after end of input\n",
                t ? t->line : -1, t ? t->col : -1);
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
