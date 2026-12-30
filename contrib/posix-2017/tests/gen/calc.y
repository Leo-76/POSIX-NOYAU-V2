%{
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
static double vars[26];
static int depth;
%}
%union { double num; int var; }
%token <num> NUM
%token <var> VAR
%token PRINT END
%type <num> expr
%right '='
%left '+' '-'
%left '*' '/' '%'
%nonassoc '<'
%right UMINUS
%right '^'
%start input
%%
input : /* empty */
      | input line
      ;
line  : '\n'
      | expr '\n'                  { printf("= %g\n", $1); }
      | PRINT { depth++; } list '\n'   { printf("(%d items)\n", depth - 1); depth = 0; }
      | error '\n'                 { printf("recovered\n"); yyerrok; }
      ;
list  : expr                       { printf("item %g\n", $1); depth++; }
      | list ',' expr              { printf("item %g\n", $3); depth++; }
      ;
expr  : NUM
      | VAR                        { $$ = vars[$1]; }
      | VAR '=' expr               { $$ = vars[$1] = $3; }
      | expr '+' expr              { $$ = $1 + $3; }
      | expr '-' expr              { $$ = $1 - $3; }
      | expr '*' expr              { $$ = $1 * $3; }
      | expr '/' expr              { $$ = $1 / $3; }
      | expr '%' expr              { $$ = (int)$1 % (int)$3; }
      | expr '<' expr              { $$ = $1 < $3; }
      | expr '^' expr              { double r = 1; for (int i = 0; i < (int)$3; i++) r *= $1; $$ = r; }
      | '-' expr %prec UMINUS      { $$ = -$2; }
      | '(' expr ')'               { $$ = $2; }
      ;
%%
int yylex(void) {
    int c = getchar();
    while (c == ' ') c = getchar();
    if (c == EOF) return 0;
    if (isdigit(c)) { ungetc(c, stdin); if (scanf("%lf", &yylval.num) != 1) return 0; return NUM; }
    if (c == 'p') return PRINT;
    if (islower(c)) { yylval.var = c - 'a'; return VAR; }
    return c;
}
int yyerror(const char *s) { printf("%s\n", s); return 0; }
int main(void) { int r = yyparse(); printf("status %d errors %d\n", r, yynerrs); return 0; }
