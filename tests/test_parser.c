/*
 * Parser tests. Each case is source code plus the expected tree written as a
 * compact S-expression, or source code that must be rejected.
 */
#include "parser/ast.h"
#include "parser/parser.h"
#include "test.h"

#include <stdarg.h>

#define INPUT_PATH "build/tests/input.c"

typedef struct {
    char data[4096];
    size_t len;
} Buf;

static void put(Buf *b, const char *fmt, ...)
{
    size_t room = sizeof b->data - b->len;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b->data + b->len, room, fmt, ap);
    va_end(ap);
    if (n > 0) {
        b->len += (size_t)n < room ? (size_t)n : room - 1;
    }
}

static void put_type(Buf *b, DataType t)
{
    static const char *names[] = { "int",   "char",   "short", "long",
                                   "float", "double", "void" };
    put(b, "%s%s", t.is_unsigned ? "unsigned " : "", names[t.base]);
}

static void dump(Buf *b, const ASTNode *n);

/* A child preceded by a space; "_" marks an absent one. */
static void child(Buf *b, const ASTNode *n)
{
    put(b, " ");
    if (n) {
        dump(b, n);
    } else {
        put(b, "_");
    }
}

static void list(Buf *b, ASTNode **items, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        child(b, items[i]);
    }
}

static void dump(Buf *b, const ASTNode *n)
{
    static const char *binops[] = { "==", "!=", ">", "<", ">=", "<=",
                                    "+",  "-",  "*", "/", "%",  "?" };
    static const char *assops[] = { "=", "+=", "-=", "?" };
    static const char *unops[] = { "neg", "post++", "post--" };

    /* no default: -Wswitch warns here when a new NodeKind is added */
    switch (n->kind) {
    case NODE_INT:
        put(b, "%ld", n->data.i_lit);
        return;
    case NODE_FLOAT:
        put(b, "%g", n->data.f_lit);
        return;
    case NODE_CHAR:
        put(b, "'%c'", n->data.c_lit);
        return;
    case NODE_ID:
        put(b, "%s", n->data.id);
        return;
    case NODE_BREAK:
        put(b, "break");
        return;
    case NODE_CONTINUE:
        put(b, "continue");
        return;
    case NODE_EMPTY:
        put(b, "empty");
        return;
    case NODE_UNARY:
        put(b, "(%s", unops[n->data.unary.op]);
        child(b, n->data.unary.operand);
        break;
    case NODE_BINARY:
        put(b, "(%s", binops[n->data.binary.op]);
        child(b, n->data.binary.lhs);
        child(b, n->data.binary.rhs);
        break;
    case NODE_ASSIGN:
        put(b, "(%s", assops[n->data.assign.op]);
        child(b, n->data.assign.target);
        child(b, n->data.assign.value);
        break;
    case NODE_RET:
        put(b, "(return");
        if (n->data.ret.expr) {
            child(b, n->data.ret.expr);
        }
        break;
    case NODE_CALL:
        put(b, "(call");
        child(b, n->data.call.callee);
        list(b, n->data.call.args, n->data.call.argc);
        break;
    case NODE_INDEX:
        put(b, "(index");
        child(b, n->data.index.base);
        child(b, n->data.index.index);
        break;
    case NODE_BLOCK:
        put(b, "(block");
        list(b, n->data.block.stmts, n->data.block.n_stmts);
        break;
    case NODE_DECL:
        put(b, "(decl ");
        put_type(b, n->data.decl.type);
        put(b, " %s", n->data.decl.id);
        if (n->data.decl.arr_len) {
            put(b, "[%zu]", n->data.decl.arr_len);
        }
        if (n->data.decl.init_expr) {
            child(b, n->data.decl.init_expr);
        }
        break;
    case NODE_IF:
        put(b, "(if");
        child(b, n->data.if_stmt.condition);
        child(b, n->data.if_stmt.then_branch);
        if (n->data.if_stmt.else_branch) {
            child(b, n->data.if_stmt.else_branch);
        }
        break;
    case NODE_FOR:
        put(b, "(for");
        child(b, n->data.for_stmt.init);
        child(b, n->data.for_stmt.cond);
        child(b, n->data.for_stmt.step);
        child(b, n->data.for_stmt.body);
        break;
    case NODE_WHILE:
        put(b, "(while");
        child(b, n->data.while_stmt.cond);
        child(b, n->data.while_stmt.body);
        break;
    case NODE_DO_WHILE:
        put(b, "(do");
        child(b, n->data.do_while_stmt.body);
        child(b, n->data.do_while_stmt.cond);
        break;
    case NODE_PARAM:
        put(b, "(param ");
        put_type(b, n->data.param.type);
        put(b, " %s", n->data.param.id);
        break;
    case NODE_FUNCTION:
        put(b, "(fn ");
        put_type(b, n->data.fn.ret_type);
        put(b, " %s", n->data.fn.id);
        list(b, n->data.fn.params, n->data.fn.n_params);
        child(b, n->data.fn.body);
        break;
    case NODE_PROGRAM:
        put(b, "(program");
        list(b, n->data.program.items, n->data.program.n_items);
        break;
    }
    put(b, ")");
}

/* Parses a string through the public API. NULL if it was rejected. */
static AST *parse(const char *src)
{
    FILE *f = fopen(INPUT_PATH, "w");
    if (!f) {
        perror(INPUT_PATH);
        return NULL;
    }
    fputs(src, f);
    fclose(f);

    Parser p;
    if (Parser_init(&p, INPUT_PATH) != 0) {
        return NULL;
    }
    AST *ast = AST_parse(&p);
    Parser_deinit(&p);
    return ast;
}

/* The whole source must produce `want` (items of the program). */
static void check_tree(int line, const char *src, const char *want)
{
    tests_run++;
    AST *ast = parse(src);
    if (!ast) {
        FAIL(line, "  rejected: %s\n", src);
        return;
    }

    Buf got = { 0 };
    const Program *prog = &ast->root->data.program;
    for (size_t i = 0; i < prog->n_items; i++) {
        if (i) {
            put(&got, " ");
        }
        dump(&got, prog->items[i]);
    }

    if (strcmp(got.data, want) != 0) {
        FAIL(line, "  source: %s\n  want:   %s\n  got:    %s\n", src, want,
             got.data);
    }
    AST_deinit(&ast);
}

/* Same, for statements placed inside `int f() { ... }`. */
static void check_body(int line, const char *body, const char *want)
{
    char src[1024], full[1024];
    snprintf(src, sizeof src, "int f() { %s }", body);
    snprintf(full, sizeof full, "(fn int f (block%s%s))", *want ? " " : "",
             want);
    check_tree(line, src, full);
}

static void check_error(int line, const char *src)
{
    tests_run++;
    AST *ast = parse(src);
    if (ast) {
        FAIL(line, "  accepted invalid source: %s\n", src);
        AST_deinit(&ast);
    }
}

#define TREE(src, want) check_tree(__LINE__, src, want)
#define BODY(src, want) check_body(__LINE__, src, want)
#define ERR(src) check_error(__LINE__, src)

static void test_top_level(void)
{
    TREE("", "");
    TREE("int x;", "(decl int x)");
    TREE("int x = 5; int a[10];", "(decl int x 5) (decl int a[10])");
    TREE("void f(void) {}", "(fn void f (block))");
    TREE("int add(int a, int b) { return a + b; }",
         "(fn int add (param int a) (param int b) (block (return (+ a b))))");
}

static void test_types(void)
{
    TREE("char c = 'a';", "(decl char c 'a')");
    TREE("float x = 1.5f;", "(decl float x 1.5)");
    TREE("double y = 2.25;", "(decl double y 2.25)");
    TREE("unsigned u;", "(decl unsigned int u)");
    TREE("unsigned long int n;", "(decl unsigned long n)");
    TREE("short int s; signed char c;", "(decl short s) (decl char c)");
}

static void test_expressions(void)
{
    BODY("1 + 2 * 3;", "(+ 1 (* 2 3))");
    BODY("(1 + 2) * 3;", "(* (+ 1 2) 3)");
    BODY("8 - 4 - 2;", "(- (- 8 4) 2)");
    BODY("a % 2 == 0;", "(== (% a 2) 0)");
    BODY("a < b != c >= d;", "(!= (< a b) (>= c d))");
    BODY("-a * b;", "(* (neg a) b)");
    BODY("a = b = 1;", "(= a (= b 1))");
    BODY("a += 2; a -= 3;", "(+= a 2) (-= a 3)");
    BODY("i++; a[0]--;", "(post++ i) (post-- (index a 0))");
    BODY("v[i + 1] = 0;", "(= (index v (+ i 1)) 0)");
    BODY("g(); g(1, h(x));", "(call g) (call g 1 (call h x))");
}

static void test_statements(void)
{
    BODY("", "");
    BODY(";", "empty");
    BODY("return;", "(return)");
    BODY("{ int x; }", "(block (decl int x))");
    BODY("if (a) b = 1;", "(if a (= b 1))");
    /* dangling else belongs to the nearest if */
    BODY("if (a) if (b) x; else y;", "(if a (if b x y))");
    BODY("while (i < 10) i++;", "(while (< i 10) (post++ i))");
    BODY("do { i++; } while (i);", "(do (block (post++ i)) i)");
    BODY("for (int i = 0; i < 3; i++) ;",
         "(for (decl int i 0) (< i 3) (post++ i) empty)");
    BODY("for (;;) break;", "(for _ _ _ break)");
    BODY("while (1) { if (a) continue; break; }",
         "(while 1 (block (if a continue) break))");
}

static void test_errors(void)
{
    ERR("int x");
    ERR("void x;");
    ERR("unsigned float x;");
    ERR("int a[0];");
    ERR("int a[n];");
    ERR("int f( { }");
    ERR("int f(void x) { }");
    ERR("int f(int a,) { }");
    ERR("int f() {");
    ERR("int f() { } }");
    ERR("int f() { return 1 }");
    ERR("int f() { 1 = x; }");
    ERR("int f() { a + b = 1; }");
    ERR("int f() { 5++; }");
    ERR("int f() { g(1,); }");
    ERR("int f() { (1 + 2; }");
    ERR("int f() { if a) ; }");
    ERR("int f() { do ; while (1) }");
    ERR("int f() { if (1) int x; }");
    ERR("int f() { break; }");
    ERR("int f() { if (1) continue; }");
    ERR("int f() { while (1) ; break; }");
}

static void test_positions(void)
{
    tests_run++;
    AST *ast = parse("int x;\n  int y;");
    const Program *prog = ast ? &ast->root->data.program : NULL;
    if (!prog || prog->n_items != 2 || prog->items[1]->line != 2) {
        FAIL(__LINE__, "  second declaration should be on line 2\n");
    }
    AST_deinit(&ast);
}

int main(void)
{
    test_top_level();
    test_types();
    test_expressions();
    test_statements();
    test_errors();
    test_positions();
    return test_summary();
}