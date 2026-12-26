#include "parser/ast.h"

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
    case BINOP_MOD:
        return "%";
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

static void print_type(DataType t, FILE *out)
{
    static const char *names[] = {
        [TYPE_INT] = "int",   [TYPE_CHAR] = "char",   [TYPE_SHORT] = "short",
        [TYPE_LONG] = "long", [TYPE_FLOAT] = "float", [TYPE_DOUBLE] = "double",
        [TYPE_VOID] = "void",
    };
    fprintf(out, "%s%s", t.is_unsigned ? "unsigned " : "", names[t.base]);
}

static void print_node(const ASTNode *n, const char *label, FILE *out,
                       const char *prefix, bool is_last);

/* The text describing one node, without its children. */
static void print_header(const ASTNode *n, FILE *out)
{
    switch (n->kind) {
    case NODE_INT:
        fprintf(out, "Int(%ld)", n->data.i_lit);
        break;
    case NODE_FLOAT:
        fprintf(out, "Float(%g)", n->data.f_lit);
        break;
    case NODE_CHAR:
        fprintf(out, "Char(%c)", n->data.c_lit);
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
    case NODE_DECL:
        fputs("Decl(", out);
        print_type(n->data.decl.type, out);
        fprintf(out, " %s", n->data.decl.id);
        if (n->data.decl.arr_len > 0) {
            fprintf(out, "[%zu]", n->data.decl.arr_len);
        }
        fputc(')', out);
        break;
    case NODE_BLOCK:
        fputs("Block", out);
        break;
    case NODE_EMPTY:
        fputs("Empty", out);
        break;
    case NODE_FOR:
        fputs("For", out);
        break;
    case NODE_WHILE:
        fputs("While", out);
        break;
    case NODE_DO_WHILE:
        fputs("DoWhile", out);
        break;
    case NODE_IF:
        fputs("If", out);
        break;
    case NODE_PARAM:
        fputs("Param(", out);
        print_type(n->data.param.type, out);
        fprintf(out, " %s%s)", n->data.param.id,
                n->data.param.is_arr ? "[]" : "");
        break;
    case NODE_FUNCTION:
        fputs("Function(", out);
        print_type(n->data.fn.ret_type, out);
        fprintf(out, " %s)", n->data.fn.id);
        break;
    case NODE_BREAK:
        fputs("Break", out);
        break;
    case NODE_CONTINUE:
        fputs("Continue", out);
        break;
    case NODE_PROGRAM:
        fputs("Program", out);
        break;
    }
    fprintf(out, "  @%d:%d", n->line, n->col);
}

static void print_children(const ASTNode *n, FILE *out, const char *prefix)
{
    switch (n->kind) {
    case NODE_INT:
    case NODE_FLOAT:
    case NODE_CHAR:
    case NODE_ID:
    case NODE_PARAM:
    case NODE_BREAK:
    case NODE_CONTINUE:
    case NODE_EMPTY:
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
    case NODE_DECL:
        if (n->data.decl.init_expr) {
            print_node(n->data.decl.init_expr, "init", out, prefix, true);
        }
        break;
    case NODE_BLOCK:
        for (size_t i = 0; i < n->data.block.n_stmts; i++) {
            print_node(n->data.block.stmts[i], NULL, out, prefix,
                       i == n->data.block.n_stmts - 1);
        }
        break;
    case NODE_IF: {
        const IfStmt *s = &n->data.if_stmt;
        print_node(s->condition, "cond", out, prefix, false);
        print_node(s->then_branch, "then", out, prefix, s->else_branch == NULL);
        print_node(s->else_branch, "else", out, prefix,
                   true); // no-op when NULL
        break;
    }
    case NODE_FOR: {
        const ForStmt *s = &n->data.for_stmt;
        // init, cond and step may each be NULL, as in for (;;)
        print_node(s->init, "init", out, prefix, false);
        print_node(s->cond, "cond", out, prefix, false);
        print_node(s->step, "step", out, prefix, false);
        print_node(s->body, "body", out, prefix, true);
        break;
    }
    case NODE_WHILE: {
        const WhileStmt *s = &n->data.while_stmt;
        print_node(s->cond, "cond", out, prefix, false);
        print_node(s->body, "body", out, prefix, true);
        break;
    }

    case NODE_DO_WHILE: {
        const DoWhileStmt *s = &n->data.do_while_stmt;
        // body first, to match the source order: do { body } while (cond);
        print_node(s->body, "body", out, prefix, false);
        print_node(s->cond, "cond", out, prefix, true);
        break;
    }
    case NODE_FUNCTION:
        for (size_t i = 0; i < n->data.fn.n_params; i++) {
            char label[32];
            snprintf(label, sizeof label, "param %zu", i);
            print_node(n->data.fn.params[i], label, out, prefix, false);
        }
        print_node(n->data.fn.body, "body", out, prefix, true);
        break;
    case NODE_PROGRAM:
        for (size_t i = 0; i < n->data.program.n_items; i++) {
            print_node(n->data.program.items[i], NULL, out, prefix,
                       i == n->data.program.n_items - 1);
        }
        break;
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
