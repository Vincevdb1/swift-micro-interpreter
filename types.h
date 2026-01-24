#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  EXPR_TYPE_INT,
  EXPR_TYPE_BOOL,
  EXPR_TYPE_VAR,
  EXPR_TYPE_BINOP,
  EXPR_TYPE_UNOP,
  EXPR_TYPE_FUNC_CALL
} expr_type;

typedef enum {
  BINOP_ADD,
  BINOP_SUB,
  BINOP_MUL,
  BINOP_DIV,
  BINOP_MOD,
  BINOP_LT,
  BINOP_GT,
  BINOP_LE,
  BINOP_GE,
  BINOP_EQ,
  BINOP_NEQ,
  BINOP_AND,
  BINOP_OR
} binop_type;

typedef enum { UNOP_NOT, UNOP_NEG } unop_type;

typedef enum {
  SWIFT_TYPE_INT,
  SWIFT_TYPE_BOOL,
  SWIFT_TYPE_VOID,
  SWIFT_TYPE_UNKNOWN
} swift_type;

typedef struct expr_node expr_node;

struct expr_node {
  int line;
  expr_type type;
  swift_type eval_type; // Filled in by the typechecker
  union {
    int64_t int_val;
    bool bool_val;
    char *var_name;
    struct {
      binop_type op;
      expr_node *left;
      expr_node *right;
    } binop;
    struct {
      unop_type op;
      expr_node *operand;
    } unop;
    struct {
      char *func_name;
      struct func_call_arg *args;
    } func_call;
  } val;
};

typedef enum {
  STMT_TYPE_DECL,
  STMT_TYPE_ASSIGN,
  STMT_TYPE_RETURN,
  STMT_TYPE_EXPR,
  STMT_TYPE_IF,
  STMT_TYPE_WHILE,
  STMT_TYPE_FUNC_DECL,
  STMT_TYPE_BLOCK
} stmt_type;

typedef struct stmt_node stmt_node;
typedef struct stmt_node_list stmt_node_list;

typedef struct arg_decl {
  char *name;
  swift_type type;
  struct arg_decl *next;
} arg_decl;

typedef struct func_call_arg {
  char *label; // Can be NULL
  struct expr_node *expr;
  struct func_call_arg *next;
} func_call_arg;

struct stmt_node {
  int line;
  stmt_type type;
  union {
    struct {
      bool is_let;
      char *var_name;
      swift_type var_type;
      expr_node *expr;
    } decl;
    struct {
      char *var_name;
      expr_node *expr;
    } assign;
    struct {
      expr_node *expr;
    } ret;
    struct {
      expr_node *expr;
    } expr;
    struct {
      expr_node *cond;
      stmt_node *if_body;
      stmt_node *else_body;
    } if_stmt;
    struct {
      expr_node *cond;
      stmt_node *while_body;
    } while_stmt;
    struct {
      char *func_name;
      arg_decl *args;
      swift_type ret_type;
      stmt_node *body;
    } func_decl;
    struct {
      stmt_node_list *stmts;
    } block;
  } val;
};

struct stmt_node_list {
  stmt_node *stmt;
  stmt_node_list *next;
};

typedef stmt_node_list ast_root;

#ifdef __cplusplus
extern "C" {
#endif

expr_node *make_int_expr(int64_t val, int line);
expr_node *make_bool_expr(bool val, int line);
expr_node *make_var_expr(char *name, int line);
expr_node *make_binop_expr(binop_type op, expr_node *left, expr_node *right, int line);
expr_node *make_unop_expr(unop_type op, expr_node *operand, int line);

stmt_node *make_decl_stmt(bool is_let, char *var_name, swift_type var_type,
                          expr_node *expr, int line);
stmt_node *make_assign_stmt(char *var_name, expr_node *expr, int line);
stmt_node *make_return_stmt(expr_node *expr, int line);
stmt_node *make_expr_stmt(expr_node *expr, int line);
stmt_node *make_if_stmt(expr_node *cond, stmt_node *if_body,
                        stmt_node *else_body, int line);
stmt_node *make_while_stmt(expr_node *cond, stmt_node *while_body, int line);
stmt_node *make_func_decl_stmt(char *func_name, arg_decl *args,
                               swift_type ret_type, stmt_node *body, int line);
stmt_node *make_block_stmt(stmt_node_list *stmts, int line);

stmt_node_list *make_stmt_list(stmt_node *stmt, stmt_node_list *next);
arg_decl *make_arg_decl(char *name, swift_type type, arg_decl *next);
func_call_arg *make_func_call_arg(char *label, expr_node *expr,
                                  func_call_arg *next);
expr_node *make_func_call_expr(char *func_name, func_call_arg *args, int line);

#ifdef __cplusplus
}
#endif

#endif
