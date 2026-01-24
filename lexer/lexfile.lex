%{
#include "parser.tab.h"
#include <errno.h>

void yyerror(const char *s);

int line_nr = 1;
int col_nr = 1;

#define YY_USER_ACTION                                                         \
  yylloc.first_line = yylloc.last_line = line_nr;                              \
  yylloc.first_column = col_nr;                                                \
  col_nr += yyleng;                                                            \
  yylloc.last_column = col_nr - 1;
%}

%option nounput noinput

%x BLOCK_COMMENT

%%
"/*"          { BEGIN(BLOCK_COMMENT); }
<BLOCK_COMMENT>"*/" { BEGIN(INITIAL); }
<BLOCK_COMMENT>\n   { line_nr++; col_nr = 1; }
<BLOCK_COMMENT>.    { }

var           { return VAR; }
let           { return LET; }
if            { return IF; }
else          { return ELSE; }
while         { return WHILE; }
do            { return DO; }
func          { return FUNC; }
return        { return RETURN; }
true          { return TRUE; }
false         { return FALSE; }
Int           { return INTTYPE; }
Bool          { return BOOLTYPE; }

=             { return ASSIGN; }
:             { return COLON; }
,             { return COMMA; }
->            { return ARROW; }
\<             { return LT; }
>             { return GT; }
\<=            { return LE; }
>=            { return GE; }
==            { return EQ; }
!=            { return NEQ; }
&&            { return AND; }
\|\|            { return OR; }
!             { return NOT; }
\+            { return PLUS; }
-             { return MINUS; }
\*            { return MUL; }
\/            { return DIV; }
%             { return MOD; }
;             { return SEMICOLON; }
\(            { return LPAREN; }
\)            { return RPAREN; }
\{            { return LBRACE; }
\}            { return RBRACE; }

\/\/[^\n]*    { }
[0-9]+                 {
  errno = 0;
  yylval.int_val = strtoll(yytext, NULL, 10);
  if (errno == ERANGE) {
    yyerror("integer literal too large");
    return YYerror;
  }
  return INTEGER;
}
[a-zA-Z_][a-zA-Z0-9_]* { yylval.str_val = strdup(yytext); return IDENTIFIER; }

[ \t\r]+                 { }
\n                     { line_nr++; col_nr = 1; return NEWLINE; }

.      {
  if (yytext[0] < ' '){
    fprintf(stderr,"illegal character: ^%c",yytext[0] + '@'); 
  }
  else {
    if (yytext[0] > '~') {
      fprintf(stderr,"illegal character: \\%03o", (int) yytext[0]);
    }
    else {
      fprintf(stderr,"illegal character: %s",yytext);
    }
  }
  fprintf(stderr," at line %d column %d\n", line_nr, (col_nr-1));
}
%%

int yywrap(){
  return (1);
}
