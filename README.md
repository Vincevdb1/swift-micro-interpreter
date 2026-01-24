# swift-micro-interpreter

A small interpreter for a subset of Swift, written in C++ with Flex and Bison. It parses the program, typechecks it and then walks the AST.

## Features

- `Int` (64-bit) and `Bool` values
- Variables with `var` and constants with `let`
- Optional type annotations (`var a: Int = 5` or `var a = 5`)
- Variables declared without a value (`var c: Int`)
- Arithmetic: `+`, `-`, `*`, `/`, `%` and negative numbers
- Comparison: `<`, `>`, `<=`, `>=`, `==` and `!=` (`==` and `!=` also work on `Bool`)
- Logic: `&&`, `||` and `!`, where `&&` and `||` skip the right side when it isn't needed
- Operator precedence and parentheses
- `if`, `else if` and `else`
- `while` loops
- `do` blocks with their own scope
- Shadowing: an inner scope can reuse a name from an outer scope
- Functions with typed parameters and a return value
- Required argument labels, in the right order (`f(x: 1, y: 3)`)
- Recursive functions
- Nested functions that can use variables from the outer function
- Function overloading by labels, types and number of arguments
- `print`
- Line comments (`//`) and block comments (`/* */`)
- Optional semicolons
- Type checking before the program runs: wrong types, assigning to a `let`, undeclared variables and functions, and calls that match no function
- Syntax and type errors with line numbers
- Errors for integer overflow and for number literals that are too large
- Runtime error for division by zero

### Limitations

There are no strings, arrays or for loops. Functions always need a return type, but nothing checks that they actually return.

## Building

You need g++, make, Flex and Bison. The tests also need Python.

```
make
./build/main testfiles/factorial.swift
make test
```

## Options

- `-s` prints the source
- `-l` prints the tokens
- `-a` prints the AST
- `-d` does all three
- `-p` prints Bison's debug output
