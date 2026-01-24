#include "lexer.h"
#include "parser.tab.h"
#include <stdio.h>

void run_lexer(const char *filename) {
  yyin = fopen(filename, "r");
  int tokenid;

  while ((tokenid = yylex())) {
    printf(" %s", token_name(tokenid));

    if ((tokenid == IDENTIFIER) || (tokenid == INTEGER))
      printf("(\"%s\")", yytext);
  }
  printf("\n");
}
