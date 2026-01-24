#ifndef TYPECHECKER_H
#define TYPECHECKER_H

#include "../types.h"

#ifdef __cplusplus
extern "C" {
#endif

void typecheck_program(ast_root *root);

#ifdef __cplusplus
}
#endif

#endif // TYPECHECKER_H
