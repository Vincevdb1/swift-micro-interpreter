#include "types.h"
#include <fstream>
#include <iostream>
#include <string>

#include "interpreter/interpreter.h"
#include "lexer/lexer.h"
#include "parser/ast_printer.h"
#include "typechecker/typechecker.h"

extern "C" {
int yyparse();
extern ast_root *root;
extern FILE *yyin;
extern int yydebug;
}

void print_usage() {
  std::cout << "Usage: ./main [options] <file>" << std::endl;
  std::cout << "Options:" << std::endl;
  std::cout << "  -s, --source   Show source file" << std::endl;
  std::cout << "  -l, --lex      Show lexer output" << std::endl;
  std::cout << "  -a, --ast      Show abstract syntax tree" << std::endl;
  std::cout << "  -p, --parser   Show parser debug output" << std::endl;
  std::cout << "  -d, --debug    Activate source, lexer, and AST debug flags "
               "(excludes parser)"
            << std::endl;
  std::cout << "  -i, --input    Specify input file (e.g., -i <file>)"
            << std::endl;
  std::cout << "  -h, --help     Show this help message" << std::endl;
  std::cout << "\nFlags can be combined, e.g., -sla" << std::endl;
}

int main(int argc, char *argv[]) {
  bool show_source = false;
  bool show_lexer = false;
  bool show_ast = false;
  yydebug = 0;
  const char *filename_from_arg_position = nullptr;
  const char *filename_from_flag = nullptr;
  bool help_requested = false;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg.empty())
      continue;

    if (arg[0] == '-' && arg.length() > 1) {
      if (arg[1] == '-') {
        if (arg == "--source")
          show_source = true;
        else if (arg == "--lex")
          show_lexer = true;
        else if (arg == "--ast")
          show_ast = true;
        else if (arg == "--parser")
          yydebug = 1;
        else if (arg == "--debug") {
          show_source = true;
          show_lexer = true;
          show_ast = true;
        } else if (arg == "--input") {
          if (i + 1 < argc) {
            filename_from_flag = argv[++i];
          } else {
            std::cerr << "Error: --input requires a filename argument."
                      << std::endl;
            return 1;
          }
        } else if (arg == "--help")
          help_requested = true;
        else {
          std::cerr << "Unknown option: " << arg << std::endl;
          return 1;
        }
      } else {
        for (size_t j = 1; j < arg.length(); ++j) {
          switch (arg[j]) {
          case 's':
            show_source = true;
            break;
          case 'l':
            show_lexer = true;
            break;
          case 'a':
            show_ast = true;
            break;
          case 'p':
            yydebug = 1;
            break;
          case 'd':
            show_source = true;
            show_lexer = true;
            show_ast = true;
            break;
          case 'h':
            help_requested = true;
            break;
          case 'i':
            if (j + 1 < arg.length()) {
              filename_from_flag = argv[i] + j + 1;
            } else {
              if (i + 1 < argc) {
                filename_from_flag = argv[++i];
              } else {
                std::cerr << "Error: -i requires a filename argument."
                          << std::endl;
                return 1;
              }
            }
            j = arg.length();
            break;
          default:
            std::cerr << "Unknown flag: -" << arg[j] << std::endl;
            return 1;
          }
        }
      }
    } else {
      filename_from_arg_position = argv[i];
    }
  }

  if (help_requested) {
    print_usage();

    return 0;
  }

  const char *final_filename = nullptr;
  if (filename_from_flag) {
    final_filename = filename_from_flag;
  } else {
    final_filename = filename_from_arg_position;
  }

  if (!final_filename) {
    if (argc < 2) {
      print_usage();
    } else {
      std::cerr << "Error: No input file specified." << std::endl;
    }
    return 1;
  }

  if (show_source) {
    std::cout << "--- Source File " << final_filename << "--- " << std::endl;
    std::ifstream file(final_filename);
    if (!file.is_open()) {
      std::cerr << "Could not open file.\n";
      return 1;
    }
    std::cout << file.rdbuf();
    file.close();
    std::cout << std::endl;
  }

  if (show_lexer) {
    std::cout << "--- Lexer Output ---" << std::endl;
    run_lexer(final_filename);
    if (yyin)
      fclose(yyin);
    std::cout << std::endl;
  }

  yyin = fopen(final_filename, "r");
  if (!yyin) {
    std::cerr << "Could not open file.\n";
    return 1;
  }

  yyrestart(yyin);
  line_nr = 1;
  col_nr = 1;

  if (yydebug) {
    std::cout << "--- Parser Debug Output ---" << std::endl;
  }

  int result = yyparse();
  fclose(yyin);

  if (yydebug) {
    std::cout << std::endl;
  }

  if (result == 0) {
    // The parser builds the list back to front: "A; B;" becomes B -> A
    ast_root *reversed_root = reverse_stmt_list(root);

    if (show_ast) {
      print_ast(reversed_root);
      std::cout << std::endl;
    }

    typecheck_program(reversed_root);

    if (show_source || show_lexer || show_ast || yydebug) {
      std::cout << "--- Interpreter Output ---" << std::endl;
    }

    interpret(reversed_root);
  }

  return result;
}
