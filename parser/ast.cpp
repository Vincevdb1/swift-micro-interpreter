#include "../types.h"
#include <cstring>

static char* copy_string(const char* s) {
  if (!s) return nullptr;
  size_t len = strlen(s);
  char* n = new char[len + 1];
  strcpy(n, s);
  return n;
}

expr_node *make_int_expr(int64_t val, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_INT;
  node->eval_type = SWIFT_TYPE_INT;
  node->val.int_val = val;
  return node;
}

expr_node *make_bool_expr(bool val, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_BOOL;
  node->eval_type = SWIFT_TYPE_BOOL;
  node->val.bool_val = val;
  return node;
}

expr_node *make_var_expr(char *name, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_VAR;
  node->eval_type = SWIFT_TYPE_VOID;
  node->val.var_name = copy_string(name);
  return node;
}

expr_node *make_binop_expr(binop_type op, expr_node *left, expr_node *right, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_BINOP;
  node->eval_type = SWIFT_TYPE_VOID;
  node->val.binop.op = op;
  node->val.binop.left = left;
  node->val.binop.right = right;
  return node;
}

expr_node *make_unop_expr(unop_type op, expr_node *operand, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_UNOP;
  node->eval_type = SWIFT_TYPE_VOID;
  node->val.unop.op = op;
  node->val.unop.operand = operand;
  return node;
}

expr_node *make_func_call_expr(char *func_name, func_call_arg *args, int line) {
  expr_node *node = new expr_node();
  node->line = line;
  node->type = EXPR_TYPE_FUNC_CALL;
  node->eval_type = SWIFT_TYPE_VOID;
  node->val.func_call.func_name = copy_string(func_name);
  node->val.func_call.args = args;
  return node;
}

stmt_node *make_decl_stmt(bool is_let, char *var_name, swift_type var_type,
                          expr_node *expr, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_DECL;
  node->val.decl.is_let = is_let;
  node->val.decl.var_name = copy_string(var_name);
  node->val.decl.var_type = var_type;
  node->val.decl.expr = expr;
  return node;
}

stmt_node *make_assign_stmt(char *var_name, expr_node *expr, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_ASSIGN;
  node->val.assign.var_name = copy_string(var_name);
  node->val.assign.expr = expr;
  return node;
}

stmt_node *make_return_stmt(expr_node *expr, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_RETURN;
  node->val.ret.expr = expr;
  return node;
}

stmt_node *make_expr_stmt(expr_node *expr, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_EXPR;
  node->val.expr.expr = expr;
  return node;
}

stmt_node *make_if_stmt(expr_node *cond, stmt_node *if_body,
                        stmt_node *else_body, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_IF;
  node->val.if_stmt.cond = cond;
  node->val.if_stmt.if_body = if_body;
  node->val.if_stmt.else_body = else_body;
  return node;
}

stmt_node *make_while_stmt(expr_node *cond, stmt_node *while_body, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_WHILE;
  node->val.while_stmt.cond = cond;
  node->val.while_stmt.while_body = while_body;
  return node;
}

stmt_node *make_func_decl_stmt(char *func_name, arg_decl *args,
                               swift_type ret_type, stmt_node *body, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_FUNC_DECL;
  node->val.func_decl.func_name = copy_string(func_name);
  node->val.func_decl.args = args;
  node->val.func_decl.ret_type = ret_type;
  node->val.func_decl.body = body;
  return node;
}

stmt_node *make_block_stmt(stmt_node_list *stmts, int line) {
  stmt_node *node = new stmt_node();
  node->line = line;
  node->type = STMT_TYPE_BLOCK;
  node->val.block.stmts = stmts;
  return node;
}

stmt_node_list *make_stmt_list(stmt_node *stmt, stmt_node_list *next) {
  stmt_node_list *list = new stmt_node_list();
  list->stmt = stmt;
  list->next = next;
  return list;
}

arg_decl *make_arg_decl(char *name, swift_type type, arg_decl *next) {
  arg_decl *arg = new arg_decl();
  arg->name = copy_string(name);
  arg->type = type;
  arg->next = next;
  return arg;
}

func_call_arg *make_func_call_arg(char *label, expr_node *expr,
                                  func_call_arg *next) {
  func_call_arg *arg = new func_call_arg();
  arg->label = label ? copy_string(label) : NULL;
  arg->expr = expr;
  arg->next = next;
  return arg;
}
