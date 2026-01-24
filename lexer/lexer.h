#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

extern char *yytext;
extern int yyleng;
extern FILE *yyin;

void yyrestart(FILE *new_file);
int yylex(void);

extern int line_nr;
extern int col_nr;

const char *token_name(int token);

#ifdef __cplusplus
}
#endif

void run_lexer(const char *filename);

#endif
