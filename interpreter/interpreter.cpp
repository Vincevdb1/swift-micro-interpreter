#include "interpreter.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

enum ValType { VAL_INT, VAL_BOOL, VAL_FUNC, VAL_VOID };

class Environment;

struct Value {
  ValType type;
  union {
    int64_t int_val;
    bool bool_val;
  };

  struct FuncVal {
    std::string name;
    arg_decl *args;
    stmt_node *body;
    std::shared_ptr<Environment> closure;
  };

  std::vector<FuncVal> func_vals;

  Value() : type(VAL_VOID), int_val(0) {}
  Value(int64_t v) : type(VAL_INT), int_val(v) {}
  Value(bool v) : type(VAL_BOOL), bool_val(v) {}
};

class Environment {
public:
  Environment(std::shared_ptr<Environment> parent = nullptr) : parent(parent) {}

  void define(const std::string &name, Value val) {
    if (val.type == VAL_FUNC) {
      if (values.find(name) != values.end()) {
        Value &existing = values[name];
        if (existing.type == VAL_FUNC) {
          existing.func_vals.insert(existing.func_vals.end(),
                                    val.func_vals.begin(), val.func_vals.end());
          return;
        }
      }
    }
    values[name] = val;
  }

  void assign(const std::string &name, Value val) {
    if (values.find(name) != values.end()) {
      values[name] = val;
      return;
    }
    if (parent) {
      parent->assign(name, val);
      return;
    }
    throw std::runtime_error("Undefined variable '" + name + "'");
  }

  Value get(const std::string &name) {
    if (values.find(name) != values.end()) {
      return values[name];
    }
    if (parent) {
      return parent->get(name);
    }
    throw std::runtime_error("Undefined variable '" + name + "'");
  }

private:
  std::unordered_map<std::string, Value> values;
  std::shared_ptr<Environment> parent;
};

// Thrown to unwind the call stack on return
struct ReturnException {
  Value val;
};

Value eval(expr_node *expr, std::shared_ptr<Environment> env);
void exec(stmt_node *stmt, std::shared_ptr<Environment> env);
void exec_block(stmt_node_list *stmts, std::shared_ptr<Environment> env);

static void overflow_crash() {
  std::cout.flush();
  std::cerr << "Runtime Error: Integer overflow" << std::endl;
  abort();
}

static int64_t checked_add(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_add_overflow(left, right, &result))
    overflow_crash();
  return result;
}

static int64_t checked_sub(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_sub_overflow(left, right, &result))
    overflow_crash();
  return result;
}

static int64_t checked_mul(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_mul_overflow(left, right, &result))
    overflow_crash();
  return result;
}

// Same type on both sides, the typechecker guarantees it
static bool values_equal(const Value &left, const Value &right) {
  if (left.type == VAL_BOOL)
    return left.bool_val == right.bool_val;
  return left.int_val == right.int_val;
}

Value eval(expr_node *expr, std::shared_ptr<Environment> env) {
  if (!expr)
    return Value();

  switch (expr->type) {
  case EXPR_TYPE_INT:
    return Value(expr->val.int_val);
  case EXPR_TYPE_BOOL:
    return Value(expr->val.bool_val);
  case EXPR_TYPE_VAR:
    return env->get(expr->val.var_name);
  case EXPR_TYPE_BINOP: {
    Value left = eval(expr->val.binop.left, env);

    // Short-circuit
    if (expr->val.binop.op == BINOP_AND && !left.bool_val)
      return Value(false);
    if (expr->val.binop.op == BINOP_OR && left.bool_val)
      return Value(true);

    Value right = eval(expr->val.binop.right, env);

    switch (expr->val.binop.op) {
    case BINOP_ADD:
      return Value(checked_add(left.int_val, right.int_val));
    case BINOP_SUB:
      return Value(checked_sub(left.int_val, right.int_val));
    case BINOP_MUL:
      return Value(checked_mul(left.int_val, right.int_val));
    case BINOP_DIV:
      if (right.int_val == 0) {
        throw std::runtime_error("Division by zero");
      }
      if (left.int_val == INT64_MIN && right.int_val == -1)
        overflow_crash();
      return Value(left.int_val / right.int_val);
    case BINOP_MOD:
      if (right.int_val == 0) {
        throw std::runtime_error("Division by zero");
      }
      if (left.int_val == INT64_MIN && right.int_val == -1)
        overflow_crash();
      return Value(left.int_val % right.int_val);
    case BINOP_LT:
      return Value(left.int_val < right.int_val);
    case BINOP_GT:
      return Value(left.int_val > right.int_val);
    case BINOP_LE:
      return Value(left.int_val <= right.int_val);
    case BINOP_GE:
      return Value(left.int_val >= right.int_val);
    case BINOP_EQ:
      return Value(values_equal(left, right));
    case BINOP_NEQ:
      return Value(!values_equal(left, right));
    case BINOP_AND:
      return Value(right.bool_val);
    case BINOP_OR:
      return Value(right.bool_val);
    default:
      throw std::runtime_error("Unknown binary operator");
    }
  }
  case EXPR_TYPE_UNOP: {
    Value operand = eval(expr->val.unop.operand, env);
    if (expr->val.unop.op == UNOP_NOT)
      return Value(!operand.bool_val);
    if (expr->val.unop.op == UNOP_NEG)
      return Value(checked_sub(0, operand.int_val));
    throw std::runtime_error("Unknown unary operator");
  }
  case EXPR_TYPE_FUNC_CALL: {
    std::string name = expr->val.func_call.func_name;
    if (name == "print") {
      func_call_arg *arg = expr->val.func_call.args;
      while (arg) {
        Value v = eval(arg->expr, env);
        if (v.type == VAL_INT)
          std::cout << v.int_val;
        else if (v.type == VAL_BOOL)
          std::cout << (v.bool_val ? "true" : "false");
        else
          std::cout << "nil";

        if (arg->next)
          std::cout << " ";
        arg = arg->next;
      }
      std::cout << std::endl;
      return Value();
    }

    Value func_set = env->get(name);
    if (func_set.type != VAL_FUNC)
      throw std::runtime_error("Not a function: " + name);

    struct ArgVal {
      std::string label;
      Value val;
    };
    std::vector<ArgVal> argValues;
    func_call_arg *arg = expr->val.func_call.args;
    while (arg) {
      Value v = eval(arg->expr, env);
      std::string label = arg->label ? arg->label : "";
      argValues.push_back({label, v});
      arg = arg->next;
    }

    Value::FuncVal *match = nullptr;
    for (auto &candidate : func_set.func_vals) {
      arg_decl *declArgs = candidate.args;
      bool isMatch = true;
      size_t i = 0;

      while (declArgs && i < argValues.size()) {
        std::string declLabel = declArgs->name;
        if (declLabel != argValues[i].label) {
          isMatch = false;
          break;
        }

        if ((declArgs->type == SWIFT_TYPE_INT &&
             argValues[i].val.type != VAL_INT) ||
            (declArgs->type == SWIFT_TYPE_BOOL &&
             argValues[i].val.type != VAL_BOOL)) {
          isMatch = false;
          break;
        }

        declArgs = declArgs->next;
        i++;
      }

      if (isMatch && !declArgs && i == argValues.size()) {
        match = &candidate;
        break;
      }
    }

    if (!match)
      throw std::runtime_error("No matching overload for function: " + name);

    auto callEnv = std::make_shared<Environment>(match->closure);
    arg_decl *declArgs = match->args;
    for (const auto &argVal : argValues) {
      callEnv->define(declArgs->name, argVal.val);
      declArgs = declArgs->next;
    }

    try {
      exec(match->body, callEnv);
    } catch (ReturnException &e) {
      return e.val;
    }
    return Value();
  }
  }
  return Value();
}

void exec(stmt_node *stmt, std::shared_ptr<Environment> env) {
  if (!stmt)
    return;
  switch (stmt->type) {
  case STMT_TYPE_DECL: {
    Value val = eval(stmt->val.decl.expr, env);
    env->define(stmt->val.decl.var_name, val);
    break;
  }
  case STMT_TYPE_ASSIGN: {
    Value val = eval(stmt->val.assign.expr, env);
    env->assign(stmt->val.assign.var_name, val);
    break;
  }
  case STMT_TYPE_RETURN: {
    Value val = eval(stmt->val.ret.expr, env);
    throw ReturnException{val};
  }
  case STMT_TYPE_EXPR: {
    eval(stmt->val.expr.expr, env);
    break;
  }
  case STMT_TYPE_IF: {
    Value cond = eval(stmt->val.if_stmt.cond, env);
    if (cond.bool_val) {
      exec(stmt->val.if_stmt.if_body, env);
    } else if (stmt->val.if_stmt.else_body) {
      exec(stmt->val.if_stmt.else_body, env);
    }
    break;
  }
  case STMT_TYPE_WHILE: {
    while (eval(stmt->val.while_stmt.cond, env).bool_val) {
      exec(stmt->val.while_stmt.while_body, env);
    }
    break;
  }
  case STMT_TYPE_FUNC_DECL: {
    Value func;
    func.type = VAL_FUNC;
    Value::FuncVal fv;
    fv.name = stmt->val.func_decl.func_name;
    fv.args = stmt->val.func_decl.args;
    fv.body = stmt->val.func_decl.body;
    fv.closure = env;
    func.func_vals.push_back(fv);
    env->define(stmt->val.func_decl.func_name, func);
    break;
  }
  case STMT_TYPE_BLOCK: {
    auto blockEnv = std::make_shared<Environment>(env);
    exec_block(stmt->val.block.stmts, blockEnv);
    break;
  }
  }
}

void exec_block(stmt_node_list *stmts, std::shared_ptr<Environment> env) {
  stmt_node_list *current = stmts;

  while (current) {
    exec(current->stmt, env);
    current = current->next;
  }
}

void interpret(ast_root *root) {
  std::shared_ptr<Environment> globalEnv = std::make_shared<Environment>();

  stmt_node_list *current = root;

  try {
    while (current) {
      exec(current->stmt, globalEnv);
      current = current->next;
    }
  } catch (std::exception &e) {
    std::cerr << "Runtime Error: " << e.what() << std::endl;
  }
}
