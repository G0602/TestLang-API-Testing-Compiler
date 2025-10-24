%{
#include "parser.tab.h"
#include <string.h>
#include <stdlib.h>

// Support for triple-quoted (multiline) strings using a start condition and buffer
static char *mstr_buf = NULL;
static size_t mstr_cap = 0;
static size_t mstr_len = 0;
static void mstr_reset() {
    if (mstr_buf) { free(mstr_buf); mstr_buf = NULL; }
    mstr_cap = 0; mstr_len = 0;
}
static void mstr_append_char(char c) {
    if (mstr_len + 2 >= mstr_cap) {
        mstr_cap = mstr_cap ? mstr_cap * 2 : 256;
        mstr_buf = (char*)realloc(mstr_buf, mstr_cap);
    }
    mstr_buf[mstr_len++] = c;
    mstr_buf[mstr_len] = '\0';
}
static char* mstr_finalize_as_quoted() {
    // Convert collected raw content into a standard double-quoted C string literal
    // with necessary escapes for Java source: \  \"  \n  \r  \t
    size_t outcap = mstr_len * 2 + 3;
    char *out = (char*)malloc(outcap);
    size_t j = 0;
    out[j++] = '"';
    for (size_t i = 0; i < mstr_len; i++) {
        char c = mstr_buf[i];
        if (j + 3 >= outcap) { outcap *= 2; out = (char*)realloc(out, outcap); }
        switch (c) {
            case '\\': out[j++] = '\\'; out[j++] = '\\'; break;
            case '"':  out[j++] = '\\'; out[j++] = '"';  break;
            case '\n': out[j++] = '\\'; out[j++] = 'n';   break;
            case '\r': out[j++] = '\\'; out[j++] = 'r';   break;
            case '\t': out[j++] = '\\'; out[j++] = 't';   break;
            default:    out[j++] = c;                        break;
        }
    }
    out[j++] = '"';
    out[j] = '\0';
    return out;
}
%}

%option noyywrap
%option yylineno

%x MSTR

%%
"\"\"\""            { mstr_reset(); BEGIN(MSTR); }

<MSTR>"\"\"\""      {
                        char *q = mstr_finalize_as_quoted();
                        yylval.str = q;
                        BEGIN(INITIAL);
                        return STRING;
                      }
<MSTR>\n              { mstr_append_char('\n'); }
<MSTR>.               { mstr_append_char(yytext[0]); }
<MSTR><<EOF>>         { fprintf(stderr, "Unterminated triple-quoted string at line %d\n", yylineno); fprintf(stderr, "Failed to create Java test file.\n"); exit(EXIT_FAILURE); }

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