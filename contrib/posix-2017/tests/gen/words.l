%{
#include <stdio.h>
static int words, numbers, lines, depth;
%}
DIGIT   [0-9]
ID      [[:alpha:]_][[:alnum:]_]*
%x COMMENT STR
%s SPECIAL
%%
    int strn = 0;
"/*"                    { BEGIN COMMENT; depth++; }
<COMMENT>"*/"           { if (!--depth) BEGIN INITIAL; }
<COMMENT>.|\n           ;
\"                      { BEGIN STR; strn = 0; }
<STR>\"                 { printf("string(%d)\n", strn); BEGIN INITIAL; }
<STR>\\.                { strn++; }
<STR>[^"\\]             { strn++; }
^"#".*                  { printf("directive: %s\n", yytext); }
"go"                    { BEGIN SPECIAL; printf("special on\n"); }
<SPECIAL>"stop"         { BEGIN 0; printf("special off\n"); }
"pink"                  { printf("saw pink\n"); REJECT; }
"mega-"                 { yymore(); }
"kludge"                { printf("token %s\n", yytext); }
"abcdef"                { yyless(3); printf("less %s\n", yytext); }
"@"                     { int c = input(); printf("after-at %c\n", c); unput('z'); }
if/[ \t]*"("            { printf("if-call\n"); }
if|while                { printf("keyword %s\n", yytext); }
{ID}                    { words++; printf("id %s %d\n", yytext, (int)yyleng); }
{DIGIT}+"."{DIGIT}*     { printf("float %s\n", yytext); }
{DIGIT}{2,3}            { printf("short %s\n", yytext); numbers++; }
{DIGIT}+                { printf("int %s\n", yytext); numbers++; }
foo$                    { printf("foo-at-end\n"); }
"<="|">="               |
"=="                    { printf("relop %s\n", yytext); }
[ \t]+                  ;
\n                      { lines++; }
%%
int yywrap(void) { return 1; }
int main(void) {
    yylex();
    printf("%d words, %d numbers, %d lines\n", words, numbers, lines);
    return 0;
}
