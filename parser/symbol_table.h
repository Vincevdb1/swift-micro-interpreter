#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "../types.h"
#include <string>
#include <stdbool.h>

struct symbol {
  std::string name;
  swift_type type;
  bool is_let;
  bool is_function;
  arg_decl *args;
};

struct symbol_table_node {
  symbol *sym;
  symbol_table_node *next;
};

struct symbol_table_scope {
  symbol_table_node *head;
  symbol_table_scope *parent;
};

symbol_table_scope *create_scope(symbol_table_scope *parent);
void destroy_scope(symbol_table_scope *scope);

bool add_symbol(symbol_table_scope *scope, const std::string& name, swift_type type,
                bool is_let, bool is_function, arg_decl *args);
symbol *find_symbol(symbol_table_scope *scope, const std::string& name);
symbol *find_symbol_in_current_scope(symbol_table_scope *scope,
                                     const std::string& name);
symbol *find_matching_function(symbol_table_scope *scope, const std::string& name,
                               func_call_arg *args);

#endif
