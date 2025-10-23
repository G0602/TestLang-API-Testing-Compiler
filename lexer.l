%{
#include "parser.tab.h"
#include <string.h>
#include <stdlib.h>
%}

%option noyywrap
%option yylineno

%%
"config"            { return CONFIG; }
"base_url"          { return BASE_URL; }
"header"            { return HEADER; }
"let"               { return LET; }
"test"              { return TEST; }
"GET"               { return GET; }
"POST"              { return POST; }
"PUT"               { return PUT; }
"DELETE"            { return DELETE; }
"expect"            { return EXPECT; }
"status"            { return STATUS; }
"body"              { return BODY; }
"contains"          { return CONTAINS; }
"in"                { return IN; }
".."                { return RANGE; }
[={};]              { return yytext[0]; }
"\""([^\"\\]|\\.)*"\"" {
    yylval.str = strdup(yytext);
    return STRING;
}
[0-9]+ {
    yylval.num = atoi(yytext);
    return NUMBER;
}
[A-Za-z_][A-Za-z0-9_]* {
    yylval.str = strdup(yytext);
    return IDENT;
}
"//".*              { /* skip comment */ }
[ \t\r\n]+          { /* skip whitespace */ }
.                   { printf("Unknown char: %s at line %d\n", yytext, yylineno); fprintf(stderr, "Failed to create Java test file.\n"); exit(EXIT_FAILURE); }
%%