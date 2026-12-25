# parser

A parser for a subset of C, written in C11. It takes the tokens produced by the [lexer](lexer/), builds an **Abstract Syntax Tree (AST)** and prints it.

All AST nodes, child arrays and identifier strings live in an **arena allocator**, so the whole tree is released at once with `AST_deinit`.

## Installation

### Requirements

- `git`
- `make`
- A C compiler with C11 support, such as GCC or Clang, available as `cc` (the lexer also calls `gcc` by name)

### Clone and build

```sh
git clone https://github.com/MiguelLoranca/parser.git
cd parser
make
```

This builds the lexer library (`lexer/build/liblexer.a`) and then the parser (`build/parser`). There is no system-wide install step; the program runs from the project folder.

## Running the parser

```sh
make run                  # builds if needed, then parses source.c
./build/parser file.c     # parses another file
```

The program prints the token list first, then the AST.

### Tests

```sh
make tests
```

### Debug build

`DEBUG=1` builds with debug info and AddressSanitizer, and the parser also gets UndefinedBehaviorSanitizer (your compiler needs to support them):

```sh
make clean && make DEBUG=1 run
make clean && make DEBUG=1 tests
```

Run `make clean` when switching between normal and debug builds, because `make` does not rebuild files just because the flags changed.

### Cleaning

```sh
make clean                # removes the parser and lexer build files
```

## How it works

- **Top-down, recursive descent:** there is roughly one function per grammar rule, starting at the program and working down to the tokens.
- **Precedence climbing:** binary operators are parsed with a precedence table instead of one function per precedence level.

### Operator precedence

| Precedence   | Operators         | Associativity |
|--------------|-------------------|---------------|
| 4 (tightest) | `*` `/` `%`       | left          |
| 3            | `+` `-`           | left          |
| 2            | `<` `>` `<=` `>=` | left          |
| 1            | `==` `!=`         | left          |

Unary `-` and postfix `++` / `--` bind tighter than any binary operator. Assignment (`=` `+=` `-=`) binds loosest and is right-associative.

## Grammar

Notation: `"x"` is a literal token, `[ x ]` is optional, `{ x }` repeats zero or more times, and `|` separates alternatives.

```ebnf
program     = { function | declaration } ;

function    = return_type ID "(" [ params ] ")" block ;
return_type = datatype | "void" ;
datatype    = [ sign ] "char"
            | [ sign ] "short" [ "int" ]
            | [ sign ] "int"
            | [ sign ] "long" [ "int" ]
            | sign
            | "float"
            | "double" ;
sign        = "signed" | "unsigned" ;
params      = "void" | param { "," param } ;
param       = datatype ID [ "[" "]" ] ;

declaration = datatype ID [ "=" expr | "[" INTEGER "]" ] ";" ;

block       = "{" { declaration | statement } "}" ;

statement   = block
            | if_stmt
            | for_stmt
            | while_stmt
            | do_while
            | return_stmt
            | break
            | continue
            | expr_stmt ;

if_stmt     = "if" "(" expr ")" statement [ "else" statement ] ;
for_stmt    = "for" "(" for_init [ expr ] ";" [ expr ] ")" statement ;
for_init    = declaration | expr_stmt ;
while_stmt  = "while" "(" expr ")" statement ;
do_while    = "do" statement "while" "(" expr ")" ";" ;
break       = "break" ";" ;
continue    = "continue" ";" ;
return_stmt = "return" [ expr ] ";" ;
expr_stmt   = [ expr ] ";" ;

expr        = binary [ assign_op expr ] ;
assign_op   = "=" | "+=" | "-=" ;

binary      = unary { binary_op unary } ;   (* see the precedence table *)
unary       = "-" unary | primary [ "++" | "--" ] ;

primary     = INTEGER | FLOAT | CHAR
            | "(" expr ")"
            | ID [ "[" expr "]" | "(" [ args ] ")" ] ;
args        = expr { "," expr } ;
```

The left side of an assignment, and the operand of `++` / `--`, must be a variable or an array element.

## What is supported

- **Types:** `char`, `short`, `int`, `long`, `float` and `double`, with `signed` / `unsigned` on the integer types; `void` as a return type
- **Top level:** functions and global variables
- **Variables:** declarations, initializers and fixed-size arrays
- **Control flow:** `if` / `else`, `for`, `while`, `do while`, `break` and `continue` (inside loops), `return`, blocks and empty statements
- **Expressions:** integer, floating and character literals, arithmetic, comparisons, assignment, unary minus, postfix `++` / `--`, array indexing and function calls

### Not supported yet

- `long long`, `long double`, `_Bool`, pointers and structs
- Escape sequences in character literals, such as `'\n'`
- Logical and bitwise operators
- Prefix `++` / `--`, `*=`, `/=`
- Array initializers and several variables in one declaration
- Function prototypes (every function needs a body)
- Semantic analysis (for example, undeclared variables are not reported)

Array parameters such as `int a[]` are accepted, but the AST does not record that they are arrays.

## Using the API

`app.c` shows the whole flow: it initializes the parser (which runs the lexer), prints the tokens, builds the AST, prints it and frees it. The parser can be released before the AST is used, because the tree keeps its own copies of the strings in its arena.

```c
#include <lexer/lexer.h>

#include "parser/parser.h"
#include "parser/ast.h"

#include <lexer/token_arr.h>
#include <stdio.h>
#include <stdlib.h>

static const char *resolve_path(const int argc, char **argv);

int main(int argc, char **argv)
{
    const char *src_path = resolve_path(argc, argv);

    Parser p;
    if (Parser_init(&p, src_path) != 0) {
        return 1;
    }

    (void)token_arr_println(lexer_tokens(p.lexer));

    AST *ast = AST_parse(&p);
    Parser_deinit(&p);
    if (!ast) {
        return 1;
    }

    AST_print(ast, stdout);

    AST_deinit(&ast);

    return 0;
}

static const char *resolve_path(const int argc, char **argv)
{
    const char *DEFAULT_PATH = "source.c";

    if (argc == 2) {
        return argv[1];
    }

    if (argc > 2) {
        fprintf(stderr, "usage > %s [path]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    fprintf(stderr, "no path was given, using default '%s'\n", DEFAULT_PATH);
    return DEFAULT_PATH;
}
```

## Example

```c
int total = 0;

int sum(int n)
{
    for (int i = 0; i < n; i++) {
        total += i;
    }
    return total;
}
```

For this input, `AST_print` shows the following tree. Each node ends with its `@line:column`.

```text
Program  @1:1
├── Decl(int total)  @1:5
│   └── init: Int(0)  @1:13
└── Function(int sum)  @3:1
    ├── param 0: Param(int n)  @3:9
    └── body: Block  @4:1
        ├── For  @5:5
        │   ├── init: Decl(int i)  @5:14
        │   │   └── init: Int(0)  @5:18
        │   ├── cond: Binary(<)  @5:23
        │   │   ├── lhs: Id(i)  @5:21
        │   │   └── rhs: Id(n)  @5:25
        │   ├── step: Unary(post++)  @5:29
        │   │   └── Id(i)  @5:28
        │   └── body: Block  @5:33
        │       └── Assign(+=)  @6:15
        │           ├── target: Id(total)  @6:9
        │           └── value: Id(i)  @6:18
        └── Return  @8:5
            └── Id(total)  @8:12
```

## Project structure

```
include/parser/   public headers: parser.h, ast.h
include/utils/    arena.h, genccontainer_vector.h
src/parser/       parser.c, parser_internal.c/h, token_convert.c/h
src/ast/          ast.c, ast_print.c
src/utils/        arena.c
lexer/            lexer sub-project (builds liblexer.a)
tests/            parser tests
app.c             entry point
grammar.txt       grammar notes
`````
