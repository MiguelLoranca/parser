#include "parser/parser.h"
#include "parser/ast.h"

// Reads a type starting n tokens ahead. Returns its length in tokens, 0 if none.
size_t scan_type(const Parser *p, size_t n, DataType *out)
{
    size_t i = n;
    const Token *t = Parser_peek_ahead(p, i);
    bool has_sign = false;
    bool is_unsigned = false;

    if (t && (t->type == TOK_KW_SIGNED || t->type == TOK_KW_UNSIGNED)) {
        has_sign = true;
        is_unsigned = t->type == TOK_KW_UNSIGNED;
        t = Parser_peek_ahead(p, ++i);
    }

    BaseType base = TYPE_INT; // plain "unsigned" means unsigned int
    bool has_base = true;
    switch (t ? t->type : TOK_EOF) {
    case TOK_KW_INT:
        base = TYPE_INT;
        break;
    case TOK_KW_CHAR:
        base = TYPE_CHAR;
        break;
    case TOK_KW_SHORT:
        base = TYPE_SHORT;
        break;
    case TOK_KW_LONG:
        base = TYPE_LONG;
        break;
    case TOK_KW_FLOAT:
        base = TYPE_FLOAT;
        break;
    case TOK_KW_DOUBLE:
        base = TYPE_DOUBLE;
        break;
    case TOK_KW_VOID:
        base = TYPE_VOID;
        break;
    default:
        has_base = false;
        break;
    }

    if (has_base) {
        i++;
    } else if (!has_sign) {
        return 0;
    }

    if (base == TYPE_SHORT || base == TYPE_LONG) { // "short int", "long int"
        t = Parser_peek_ahead(p, i);
        if (t && t->type == TOK_KW_INT) {
            i++;
        }
    }

    if (has_sign &&
        (base == TYPE_FLOAT || base == TYPE_DOUBLE || base == TYPE_VOID)) {
        return 0;
    }

    *out = (DataType){ .base = base, .is_unsigned = is_unsigned };
    return i - n;
}

bool parse_type(Parser *p, DataType *out)
{
    size_t len = scan_type(p, 0, out);
    p->tok_pos += len;
    return len > 0;
}
