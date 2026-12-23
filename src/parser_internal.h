#ifndef PARSER_INTERNAL_H
#define PARSER_INTERNAL_H

#include "parser/parser.h"
#include "parser/ast.h"

#include <stdbool.h>

size_t scan_type(const Parser *p, size_t n, DataType *out);
bool parse_type(Parser *p, DataType *out);

#endif // PARSER_INTERNAL_H
