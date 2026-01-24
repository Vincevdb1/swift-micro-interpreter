#include "ast_printer.h"
#include <iostream>
#include <stdio.h>
#include <string>

static void print_expr_tree(expr_node *expr, const std::string &prefix,
                            bool is_last);
static void print_stmt_tree(stmt_node *stmt, const std::string &prefix,
                            bool is_last);

static std::string get_child_prefix(const std::string &current_prefix,
                                    bool is_last) {
  return current_prefix + (is_last ? "    " : "│   ");
}

static const char *binop_to_string(binop_type op) {
  switch (op) {
  case BINOP_ADD:
    return "+";
  case BINOP_SUB:
    return "-";
  case BINOP_MUL:
    return "*";
  case BINOP_DIV:
    return "/";
  case BINOP_MOD:
    return "%";
  case BINOP_LT:
    return "<";
  case BINOP_GT:
    return ">";
  case BINOP_LE:
    return "<=";
  case BINOP_GE:
    return ">=";
  case BINOP_EQ:
    return "==";
  case BINOP_NEQ:
    return "!=";
  case BINOP_AND:
    return "&&";
  case BINOP_OR:
    return "||";
  default:
    return "?";
  }
}

static const char *unop_to_string(unop_type op) {
  switch (op) {
  case UNOP_NOT:
    return "!";
  case UNOP_NEG:
    return "-";
  default:
    return "?";
  }
}

static const char *type_to_string(swift_type type) {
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

static void print_expr_tree(expr_node *expr, const std::string &prefix,
                            bool is_last) {
  if (!expr)
    return;

  std::cout << prefix << (is_last ? "└── " : "├── ");

  switch (expr->type) {
  case EXPR_TYPE_INT:
    std::cout << "IntLiteral: " << expr->val.int_val << "\n";
    break;
  case EXPR_TYPE_BOOL:
    std::cout << "BoolLiteral: " << (expr->val.bool_val ? "true" : "false")
              << "\n";
    break;
  case EXPR_TYPE_VAR:
    std::cout << "Var: " << expr->val.var_name << "\n";
    break;
  case EXPR_TYPE_BINOP: {
    std::cout << "BinaryOp: " << binop_to_string(expr->val.binop.op) << "\n";
    std::string binop_prefix = get_child_prefix(prefix, is_last);
    print_expr_tree(expr->val.binop.left, binop_prefix, false);
    print_expr_tree(expr->val.binop.right, binop_prefix, true);
    break;
  }
  case EXPR_TYPE_UNOP: {
    std::cout << "UnaryOp: " << unop_to_string(expr->val.unop.op) << "\n";
    std::string unop_prefix = get_child_prefix(prefix, is_last);
    print_expr_tree(expr->val.unop.operand, unop_prefix, true);
    break;
  }
  case EXPR_TYPE_FUNC_CALL: {
    std::cout << "FuncCall: " << expr->val.func_call.func_name << "\n";
    if (expr->val.func_call.args) {
      std::string func_prefix = get_child_prefix(prefix, is_last);
      std::cout << func_prefix << "└── Args:\n";
      std::string args_prefix = get_child_prefix(func_prefix, true);

      func_call_arg *arg = expr->val.func_call.args;
      while (arg) {
        std::string labelBuf;
        if (arg->label)
          labelBuf = std::string("Label: ") + arg->label;
        else
          labelBuf = "No Label";

        std::cout << args_prefix << (arg->next ? "├──" : "└──") << " "
                  << labelBuf << "\n";

        std::string arg_val_prefix =
            get_child_prefix(args_prefix, arg->next == NULL);
        print_expr_tree(arg->expr, arg_val_prefix, true);

        arg = arg->next;
      }
    }
    break;
  }
  }
}

static void print_stmt_tree(stmt_node *stmt, const std::string &prefix,
                            bool is_last) {
  if (!stmt)
    return;

  std::cout << prefix << (is_last ? "└── " : "├── ");

  std::string child_prefix = get_child_prefix(prefix, is_last);

  switch (stmt->type) {
  case STMT_TYPE_DECL:
    std::cout << "Decl (" << (stmt->val.decl.is_let ? "let" : "var")
              << "): " << stmt->val.decl.var_name << " ("
              << type_to_string(stmt->val.decl.var_type) << ")\n";
    if (stmt->val.decl.expr) {
      print_expr_tree(stmt->val.decl.expr, child_prefix, true);
    }
    break;
  case STMT_TYPE_ASSIGN:
    std::cout << "Assign: " << stmt->val.assign.var_name << "\n";
    print_expr_tree(stmt->val.assign.expr, child_prefix, true);
    break;
  case STMT_TYPE_RETURN:
    std::cout << "Return\n";
    if (stmt->val.ret.expr) {
      print_expr_tree(stmt->val.ret.expr, child_prefix, true);
    }
    break;
  case STMT_TYPE_EXPR:
    std::cout << "ExprStmt\n";
    print_expr_tree(stmt->val.expr.expr, child_prefix, true);
    break;
  case STMT_TYPE_IF: {
    std::cout << "If\n";
    bool has_else = (stmt->val.if_stmt.else_body != NULL);

    std::cout << child_prefix << "├── Condition:\n";
    std::string cond_prefix = get_child_prefix(child_prefix, false);
    print_expr_tree(stmt->val.if_stmt.cond, cond_prefix, true);

    std::cout << child_prefix << (has_else ? "├── " : "└── ") << "Then:\n";
    std::string then_prefix = get_child_prefix(child_prefix, !has_else);
    print_stmt_tree(stmt->val.if_stmt.if_body, then_prefix, true);

    if (has_else) {
      std::cout << child_prefix << "└── Else:\n";
      std::string else_prefix = get_child_prefix(child_prefix, true);
      print_stmt_tree(stmt->val.if_stmt.else_body, else_prefix, true);
    }
    break;
  }
  case STMT_TYPE_WHILE: {
    std::cout << "While\n";

    std::cout << child_prefix << "├── Condition:\n";
    std::string wcond_prefix = get_child_prefix(child_prefix, false);
    print_expr_tree(stmt->val.while_stmt.cond, wcond_prefix, true);

    std::cout << child_prefix << "└── Body:\n";
    std::string wbody_prefix = get_child_prefix(child_prefix, true);
    print_stmt_tree(stmt->val.while_stmt.while_body, wbody_prefix, true);
    break;
  }
  case STMT_TYPE_FUNC_DECL: {
    std::cout << "FuncDecl: " << stmt->val.func_decl.func_name << " -> "
              << type_to_string(stmt->val.func_decl.ret_type) << "\n";
    arg_decl *arg = stmt->val.func_decl.args;
    while (arg) {
      std::cout << child_prefix << "├── Arg: " << arg->name << " ("
                << type_to_string(arg->type) << ")\n";
      arg = arg->next;
    }
    print_stmt_tree(stmt->val.func_decl.body, child_prefix, true);
    break;
  }
  case STMT_TYPE_BLOCK: {
    std::cout << "Block\n";
    stmt_node_list *list = stmt->val.block.stmts;
    while (list) {
      print_stmt_tree(list->stmt, child_prefix, list->next == NULL);
      list = list->next;
    }
    break;
  }
  }
}

stmt_node_list *reverse_stmt_list(stmt_node_list *list);
static void reverse_stmt_children(stmt_node *stmt);

stmt_node_list *reverse_stmt_list(stmt_node_list *list) {
  stmt_node_list *prev = NULL;
  stmt_node_list *current = list;
  stmt_node_list *next = NULL;
  while (current != NULL) {
    reverse_stmt_children(current->stmt);

    next = current->next;
    current->next = prev;
    prev = current;
    current = next;
  }
  return prev;
}

static void reverse_stmt_children(stmt_node *stmt) {
  if (!stmt)
    return;
  switch (stmt->type) {
  case STMT_TYPE_BLOCK:
    stmt->val.block.stmts = reverse_stmt_list(stmt->val.block.stmts);
    break;
  case STMT_TYPE_IF:
    reverse_stmt_children(stmt->val.if_stmt.if_body);
    reverse_stmt_children(stmt->val.if_stmt.else_body);
    break;
  case STMT_TYPE_WHILE:
    reverse_stmt_children(stmt->val.while_stmt.while_body);
    break;
  case STMT_TYPE_FUNC_DECL:
    reverse_stmt_children(stmt->val.func_decl.body);
    break;
  default:
    break;
  }
}

void print_ast(ast_root *root) {
  printf("--- AST Tree ---\n");
  stmt_node_list *list = root;
  while (list) {
    print_stmt_tree(list->stmt, "", list->next == NULL);
    list = list->next;
  }
  printf("----------------\n");
}
