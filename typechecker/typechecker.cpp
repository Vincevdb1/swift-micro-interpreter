#include "typechecker.h"
#include "../parser/symbol_table.h"
#include <stdio.h>
#include <stdlib.h>

static symbol_table_scope *current_scope = NULL;
static swift_type current_func_ret_type = SWIFT_TYPE_VOID;
static bool type_error_found = false;

static void typecheck_stmt(stmt_node *stmt);
static swift_type typecheck_expr(expr_node *expr);

void type_error(int line, const char *message) {
  fprintf(stderr, "Type error at line %d: %s\n", line, message);
  type_error_found = true;
}

const char *type_to_string(swift_type type) {
  switch (type) {
  case SWIFT_TYPE_INT:
    return "Int";
  case SWIFT_TYPE_BOOL:
    return "Bool";
  case SWIFT_TYPE_VOID:
    return "Void";
  case SWIFT_TYPE_UNKNOWN:
    return "Unknown";
  default:
    return "Unknown";
  }
}

void typecheck_program(ast_root *root) {
  current_scope = create_scope(NULL);
  type_error_found = false;

  stmt_node_list *current = root;
  while (current) {
    if (current->stmt) {
      typecheck_stmt(current->stmt);
    }
    current = current->next;
  }

  destroy_scope(current_scope);
  current_scope = NULL;

  if (type_error_found) {
    exit(1);
  }
}

static void typecheck_stmt(stmt_node *stmt) {
  if (!stmt)
    return;

  switch (stmt->type) {
  case STMT_TYPE_DECL: {
    swift_type final_type = stmt->val.decl.var_type;

    if (stmt->val.decl.expr) {
      swift_type expr_type = typecheck_expr(stmt->val.decl.expr);

      if (final_type == SWIFT_TYPE_UNKNOWN) {
        final_type = expr_type;
        stmt->val.decl.var_type = final_type;
      } else {
        if (expr_type != SWIFT_TYPE_UNKNOWN && expr_type != final_type) {
          char buffer[256];

          sprintf(buffer,
                  "Mismatched types for variable '%s'. Expected %s but got %s.",
                  stmt->val.decl.var_name, type_to_string(final_type),
                  type_to_string(expr_type));
          type_error(stmt->line, buffer);
        }
      }
    } else {
      if (final_type == SWIFT_TYPE_UNKNOWN) {
        char buffer[128];
        sprintf(
            buffer,
            "Type annotation required for variable '%s' without initial value.",
            stmt->val.decl.var_name);
        type_error(stmt->line, buffer);
      }
      if (stmt->val.decl.is_let) {
        char buffer[128];
        sprintf(buffer, "Constant '%s' must be initialized.",
                stmt->val.decl.var_name);
        type_error(stmt->line, buffer);
      }
    }

    if (!add_symbol(current_scope, stmt->val.decl.var_name, final_type,
                    stmt->val.decl.is_let, false, NULL)) {
      char buffer[128];
      sprintf(buffer, "Variable '%s' already declared in this scope.",
              stmt->val.decl.var_name);
      type_error(stmt->line, buffer);
    }
    break;
  }
  case STMT_TYPE_ASSIGN: {
    symbol *sym = find_symbol(current_scope, stmt->val.assign.var_name);
    if (!sym) {
      char buffer[128];
      sprintf(buffer, "Variable '%s' not declared.", stmt->val.assign.var_name);
      type_error(stmt->line, buffer);
      return;
    }
    if (sym->is_let) {
      char buffer[128];
      sprintf(buffer, "Cannot assign to 'let' constant '%s'.",
              stmt->val.assign.var_name);
      type_error(stmt->line, buffer);
    }

    swift_type expr_type = typecheck_expr(stmt->val.assign.expr);
    if (expr_type != SWIFT_TYPE_UNKNOWN && sym->type != expr_type) {
      char buffer[256];
      sprintf(
          buffer,
          "Mismatched types for assignment to '%s'. Expected %s but got %s.",
          stmt->val.assign.var_name, type_to_string(sym->type),
          type_to_string(expr_type));
      type_error(stmt->line, buffer);
    }
    break;
  }
  case STMT_TYPE_EXPR: {
    typecheck_expr(stmt->val.expr.expr);
    break;
  }
  case STMT_TYPE_IF: {
    swift_type cond_type = typecheck_expr(stmt->val.if_stmt.cond);
    if (cond_type != SWIFT_TYPE_UNKNOWN && cond_type != SWIFT_TYPE_BOOL) {
      type_error(stmt->line, "If condition must be a Bool.");
    }
    typecheck_stmt(stmt->val.if_stmt.if_body);
    if (stmt->val.if_stmt.else_body) {
      typecheck_stmt(stmt->val.if_stmt.else_body);
    }
    break;
  }
  case STMT_TYPE_WHILE: {
    swift_type cond_type = typecheck_expr(stmt->val.while_stmt.cond);
    if (cond_type != SWIFT_TYPE_UNKNOWN && cond_type != SWIFT_TYPE_BOOL) {
      type_error(stmt->line, "While condition must be a Bool.");
    }
    typecheck_stmt(stmt->val.while_stmt.while_body);
    break;
  }
  case STMT_TYPE_RETURN: {
    swift_type expr_type = SWIFT_TYPE_VOID;
    if (stmt->val.ret.expr) {
      expr_type = typecheck_expr(stmt->val.ret.expr);
    }

    if (expr_type != SWIFT_TYPE_UNKNOWN && expr_type != current_func_ret_type) {
      char buffer[256];
      sprintf(buffer, "Return type mismatch. Expected %s but got %s.",
              type_to_string(current_func_ret_type), type_to_string(expr_type));
      type_error(stmt->line, buffer);
    }
    break;
  }
  case STMT_TYPE_FUNC_DECL: {
    // Added before the body is checked so recursion works
    if (!add_symbol(current_scope, stmt->val.func_decl.func_name,
                    stmt->val.func_decl.ret_type, true, true,
                    stmt->val.func_decl.args)) {
      char buffer[128];
      sprintf(buffer, "Function '%s' already declared in this scope.",
              stmt->val.func_decl.func_name);
      type_error(stmt->line, buffer);
    }

    symbol_table_scope *func_scope = create_scope(current_scope);

    arg_decl *arg = stmt->val.func_decl.args;
    while (arg) {
      // Swift arguments are constants
      if (!add_symbol(func_scope, arg->name, arg->type, true, false, NULL)) {
        char buffer[128];
        sprintf(buffer, "Argument '%s' already declared.", arg->name);
        type_error(stmt->line, buffer);
      }
      arg = arg->next;
    }

    swift_type prev_ret_type = current_func_ret_type;
    current_func_ret_type = stmt->val.func_decl.ret_type;

    symbol_table_scope *prev_scope = current_scope;
    current_scope = func_scope;

    typecheck_stmt(stmt->val.func_decl.body);

    current_scope = prev_scope;
    current_func_ret_type = prev_ret_type;

    destroy_scope(func_scope);
    break;
  }
  case STMT_TYPE_BLOCK: {
    current_scope = create_scope(current_scope);
    stmt_node_list *stmts = stmt->val.block.stmts;
    while (stmts) {
      typecheck_stmt(stmts->stmt);
      stmts = stmts->next;
    }
    symbol_table_scope *parent_scope = current_scope->parent;
    destroy_scope(current_scope);
    current_scope = parent_scope;

    break;
  }
  default:
    break;
  }
}

static swift_type typecheck_expr(expr_node *expr) {
  if (!expr) {
    return SWIFT_TYPE_VOID;
  }

  swift_type result_type = SWIFT_TYPE_VOID;

  switch (expr->type) {
  case EXPR_TYPE_INT:
    result_type = SWIFT_TYPE_INT;
    break;
  case EXPR_TYPE_BOOL:
    result_type = SWIFT_TYPE_BOOL;
    break;
  case EXPR_TYPE_VAR: {
    symbol *sym = find_symbol(current_scope, expr->val.var_name);
    if (!sym) {
      char buffer[128];
      sprintf(buffer, "Variable '%s' not declared.", expr->val.var_name);
      type_error(expr->line, buffer);
      result_type = SWIFT_TYPE_UNKNOWN;
    } else {
      result_type = sym->type;
    }
    break;
  }
  case EXPR_TYPE_FUNC_CALL: {
    if (strcmp(expr->val.func_call.func_name, "print") == 0) {
      func_call_arg *arg = expr->val.func_call.args;
      while (arg) {
        typecheck_expr(arg->expr);
        arg = arg->next;
      }
      result_type = SWIFT_TYPE_VOID;
      break;
    }

    func_call_arg *arg = expr->val.func_call.args;
    while (arg) {
      typecheck_expr(arg->expr);
      arg = arg->next;
    }

    symbol *sym = find_matching_function(
        current_scope, expr->val.func_call.func_name, expr->val.func_call.args);
    if (!sym) {
      symbol *any_sym =
          find_symbol(current_scope, expr->val.func_call.func_name);
      if (!any_sym) {
        char buffer[128];
        sprintf(buffer, "Function '%s' not declared.",
                expr->val.func_call.func_name);
        type_error(expr->line, buffer);
      } else {
        char buffer[256];
        sprintf(
            buffer,
            "No matching overload for call to '%s' with provided arguments.",
            expr->val.func_call.func_name);
        type_error(expr->line, buffer);
      }
      result_type = SWIFT_TYPE_UNKNOWN;
    } else {
      result_type = sym->type;
    }
    break;
  }
  case EXPR_TYPE_BINOP: {
    swift_type left_type = typecheck_expr(expr->val.binop.left);
    swift_type right_type = typecheck_expr(expr->val.binop.right);

    // Avoid cascading errors
    if (left_type == SWIFT_TYPE_UNKNOWN || right_type == SWIFT_TYPE_UNKNOWN) {
      result_type = SWIFT_TYPE_UNKNOWN;
      break;
    }

    switch (expr->val.binop.op) {
    case BINOP_ADD:
    case BINOP_SUB:
    case BINOP_MUL:
    case BINOP_DIV:
    case BINOP_MOD:
      if (left_type != SWIFT_TYPE_INT || right_type != SWIFT_TYPE_INT) {
        type_error(expr->line, "Arithmetic operators require Int operands.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_INT;
      }
      break;
    case BINOP_LT:
    case BINOP_GT:
    case BINOP_LE:
    case BINOP_GE:
      if (left_type != SWIFT_TYPE_INT || right_type != SWIFT_TYPE_INT) {
        type_error(expr->line, "Comparison operators require Int operands.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_BOOL;
      }
      break;
    case BINOP_EQ:
    case BINOP_NEQ:
      if (left_type != right_type) {
        type_error(expr->line, "Equality operators require operands of the same type.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_BOOL;
      }
      break;
    case BINOP_AND:
    case BINOP_OR:
      if (left_type != SWIFT_TYPE_BOOL || right_type != SWIFT_TYPE_BOOL) {
        type_error(expr->line, "Logical operators require Bool operands.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_BOOL;
      }
      break;
    }
    break;
  }
  case EXPR_TYPE_UNOP: {
    swift_type operand_type = typecheck_expr(expr->val.unop.operand);

    if (operand_type == SWIFT_TYPE_UNKNOWN) {
      result_type = SWIFT_TYPE_UNKNOWN;
      break;
    }

    if (expr->val.unop.op == UNOP_NOT) {
      if (operand_type != SWIFT_TYPE_BOOL) {
        type_error(expr->line, "'!' operator requires a Bool operand.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_BOOL;
      }
    } else if (expr->val.unop.op == UNOP_NEG) {
      if (operand_type != SWIFT_TYPE_INT) {
        type_error(expr->line, "'-' (unary) operator requires an Int operand.");
        result_type = SWIFT_TYPE_UNKNOWN;
      } else {
        result_type = SWIFT_TYPE_INT;
      }
    }
    break;
  }
  default:
    break;
  }

  expr->eval_type = result_type;
  return result_type;
}
