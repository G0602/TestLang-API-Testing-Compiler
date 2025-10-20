%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "CodeGen.h"

void yyerror(const char *s);
int yylex(void);
%}

%union {
    char *str;
    int num;
}

%token CONFIG BASE_URL HEADER LET TEST GET POST PUT DELETE EXPECT STATUS BODY CONTAINS
%token '=' '{' '}' ';'
%token <str> STRING IDENT
%token <num> NUMBER

%start program

%%

program
    : sections
      { end_java_file(); }
    ;

sections
    : section
    | sections section
    ;

section
    : config_block
    | var_decl
    | test_block
    ;

config_block
    : CONFIG '{' config_items '}'
    ;

config_items
    : config_item
    | config_items config_item
    ;

config_item
    : BASE_URL '=' STRING ';'
      { set_base_url($3); free($3); }
    | HEADER STRING '=' STRING ';'
      { add_default_header($2, $4); free($2); free($4); }
    ;

var_decl
    : LET IDENT '=' STRING ';'
      { define_var($2, $4); free($2); free($4); }
    | LET IDENT '=' NUMBER ';'
      { define_var_num($2, $4); free($2); }
    ;

test_block
    : TEST IDENT '{' test_statements '}'
      { begin_test($2); end_test(); free($2); }
    ;

test_statements
    : test_statement
    | test_statements test_statement
    ;

test_statement
    : r'='uest ';'
    | assertion ';'
    ;

r'='uest
    : GET STRING
      { emit_r'='uest("GET", $2); free($2); }
    | DELETE STRING
      { emit_r'='uest("DELETE", $2); free($2); }
    | POST STRING '{' r'='_body '}'
      { emit_postput("POST", $2, $4); free($2); free($4); }
    | PUT STRING '{' r'='_body '}'
      { emit_postput("PUT", $2, $4); free($2); free($4); }
    ;

r'='_body
    : BODY '=' STRING ';' { $$ = $3; }
    ;

assertion
    : EXPECT STATUS '=' NUMBER
      { emit_status_assert($4); }
    | EXPECT BODY CONTAINS STRING
      { emit_body_contains($4); free($4); }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}