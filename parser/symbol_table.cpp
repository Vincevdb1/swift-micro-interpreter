#include "symbol_table.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

symbol_table_scope *create_scope(symbol_table_scope *parent) {
  symbol_table_scope *scope = new symbol_table_scope();
  scope->head = NULL;
  scope->parent = parent;
  return scope;
}

void destroy_scope(symbol_table_scope *scope) {
  if (!scope)
    return;
  symbol_table_node *current = scope->head;
  while (current) {
    symbol_table_node *next = current->next;
    delete current->sym;
    delete current;
    current = next;
  }
  delete scope;
}

bool add_symbol(symbol_table_scope *scope, const std::string &name,
                swift_type type, bool is_let, bool is_function,
                arg_decl *args) {
  if (scope) {
    symbol_table_node *current = scope->head;
    while (current) {
      if (current->sym->name == name) {

        if (!current->sym->is_function || !is_function) {
          return false;
        }

        arg_decl *a1 = current->sym->args;
        arg_decl *a2 = args;
        bool signature_match = true;
        while (a1 && a2) {
          if (strcmp(a1->name, a2->name) != 0 || a1->type != a2->type) {
            signature_match = false;
            break;
          }
          a1 = a1->next;
          a2 = a2->next;
        }
        if (a1 || a2)
          signature_match = false;

        if (signature_match) {
          return false;
        }
      }
      current = current->next;
    }
  }

  symbol *new_sym = new symbol();
  new_sym->name = name;
  new_sym->type = type;
  new_sym->is_let = is_let;
  new_sym->is_function = is_function;
  new_sym->args = args; // Owned by the AST

  symbol_table_node *new_node = new symbol_table_node();
  new_node->sym = new_sym;
  new_node->next = scope->head;
  scope->head = new_node;

  return true;
}

symbol *find_symbol(symbol_table_scope *scope, const std::string &name) {
  symbol_table_scope *current_scope = scope;
  while (current_scope) {
    symbol *sym = find_symbol_in_current_scope(current_scope, name);
    if (sym) {
      return sym;
    }
    current_scope = current_scope->parent;
  }
  return NULL;
}

symbol *find_symbol_in_current_scope(symbol_table_scope *scope,
                                     const std::string &name) {
  if (!scope)
    return NULL;
  symbol_table_node *current = scope->head;
  while (current) {
    if (current->sym->name == name) {
      return current->sym;
    }
    current = current->next;
  }
  return NULL;
}

symbol *find_matching_function(symbol_table_scope *scope,
                               const std::string &name, func_call_arg *args) {
  symbol_table_scope *current_scope = scope;
  while (current_scope) {
    symbol_table_node *current = current_scope->head;
    while (current) {
      if (current->sym->name == name) {
        if (current->sym->is_function) {
          arg_decl *decl_arg = current->sym->args;
          func_call_arg *call_arg = args;
          bool match = true;

          while (decl_arg && call_arg) {
            if (call_arg->label == NULL ||
                strcmp(decl_arg->name, call_arg->label) != 0) {
              match = false;
              break;
            }
            if (decl_arg->type != call_arg->expr->eval_type) {
              match = false;
              break;
            }
            decl_arg = decl_arg->next;
            call_arg = call_arg->next;
          }

          if (match && !decl_arg && !call_arg) {
            return current->sym;
          }
        }
      }
      current = current->next;
    }
    current_scope = current_scope->parent;
  }
  return NULL;
}
