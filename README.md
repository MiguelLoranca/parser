# parser

A parser for a subset of C, written in C11. It takes the tokens produced by the [lexer](lexer/), builds an **Abstract Syntax Tree (AST)** and prints it.

All AST nodes, child arrays and identifier strings live in an **arena allocator**, so the whole tree is released at once with `AST_deinit`.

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

function    = ( "int" | "void" ) ID "(" [ params ] ")" block ;
params      = "void" | param { "," param } ;
param       = "int" ID [ "[" "]" ] ;

declaration = "int" ID [ "=" expr | "[" INTEGER "]" ] ";" ;

block       = "{" { declaration | statement } "}" ;

statement   = block
            | if_stmt
            | for_stmt
            | while_stmt
            | do_while
            | return_stmt
            | expr_stmt ;

if_stmt     = "if" "(" expr ")" statement [ "else" statement ] ;
for_stmt    = "for" "(" for_init [ expr ] ";" [ expr ] ")" statement ;
for_init    = declaration | expr_stmt ;
while_stmt  = "while" "(" expr ")" statement ;
do_while    = "do" statement "while" "(" expr ")" ";" ;
return_stmt = "return" [ expr ] ";" ;
expr_stmt   = [ expr ] ";" ;

expr        = binary [ assign_op expr ] ;
assign_op   = "=" | "+=" | "-=" ;

binary      = unary { binary_op unary } ;   (* see the precedence table *)
unary       = "-" unary | postfix ;
postfix     = primary [ "++" | "--" ] ;

primary     = INTEGER
            | "(" expr ")"
            | ID [ "[" expr "]" | "(" [ args ] ")" ] ;
args        = expr { "," expr } ;
```

The left side of an assignment, and the operand of `++` / `--`, must be a variable or an array element.

## What is supported

- **Types:** `int` for variables and parameters; `int` and `void` as return types
- **Top level:** functions and global variables
- **Variables:** declarations, initializers and fixed-size arrays
- **Control flow:** `if` / `else`, `for`, `while`, `do while`, `return`, blocks and empty statements
- **Expressions:** integer literals, arithmetic, comparisons, assignment, unary minus, postfix `++` / `--`, array indexing and function calls

### Not supported yet

- Other data types (`char`, `float`, pointers, structs)
- `break` and `continue`
- Logical and bitwise operators
- Prefix `++` / `--`, `*=`, `/=`
- Array initializers and several variables in one declaration
- Function prototypes (every function needs a body)
- Semantic analysis (for example, undeclared variables are not reported)

Array parameters such as `int a[]` are accepted, but the AST does not record that they are arrays.

## Example

```c
int total = 0;

int sum(int n) {
    for (int i = 0; i < n; i++) {
        total += i;
    }
    return total;
}
```

## Build and run

You need a C11 compiler with AddressSanitizer and UndefinedBehaviorSanitizer, and `make`.

```sh
make                      # builds the lexer library and the parser
make run                  # parses source.c
./build/parser file.c     # parses another file
make clean                # removes the parser's build directory
```

The program prints the token list first, then the AST.

## Project structure

```
include/parser/   parser.h, ast.h
include/utils/    arena.h, genccontainer_vector.h
src/              parser.c, ast.c, ast_print.c, arena.c
lexer/            lexer sub-project (builds liblexer.a)
app.c             entry point
grammar.txt       grammar notes
```
