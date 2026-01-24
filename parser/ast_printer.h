#ifndef AST_PRINTER_H
#define AST_PRINTER_H

#include "../types.h"

#ifdef __cplusplus
extern "C" {
#endif

stmt_node_list *reverse_stmt_list(stmt_node_list *list);
void print_ast(ast_root *root);

#ifdef __cplusplus
}
#endif

#endif // AST_PRINTER_H
