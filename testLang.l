%{
#include "parser.tab.h"
#include <string.h>
%}

%option noyywrap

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
"="                 { return EQ; }
"{"                 { return LBRACE; }
"}"                 { return RBRACE; }
";"                 { return SEMI; }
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
.                   { printf("Unknown char: %s\n", yytext); }
%%