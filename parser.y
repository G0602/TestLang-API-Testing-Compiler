%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SubFunctions.h"

extern FILE *yyin;
extern int yylineno;
extern char *yytext;

void input_error(const char *s, const char *errMessage);

void yyerror(const char *s);
int yylex(void);
%}

%union {
    char *str;
    int num;
}

%token CONFIG BASE_URL HEADER LET TEST GET POST PUT DELETE EXPECT STATUS BODY CONTAINS IN RANGE
%token <str> STRING IDENT
%token <num> NUMBER

%start program

%%

program
    : sections
      { end_java_file(); }
    ;

sections
    : test_blocks
    | opt_sections test_blocks
    ;

test_blocks
    : test_block
    | test_blocks test_block
    ;

opt_sections
    : config_block var_decls
    | config_block
    | var_decls
    ;

var_decls
    : var_decl
    | var_decls var_decl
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
    | LET NUMBER
      { input_error(yytext, "expected IDENT after 'let'"); }
    ;

test_block
    : TEST IDENT '{' { begin_test($2); } test_statements '}' 
      { end_test(); free($2); }
    ;

test_statements
    : test_statement
    | test_statements test_statement
    ;

test_statement
    : request
    | assertion ';'
    ;

request
    : GET STRING ';'
      { begin_request("GET", $2); end_request(); free($2); }
    | GET STRING '{' { begin_request("GET", $2); } request_items '}'
      { end_request(); free($2); }
    | DELETE STRING ';'
      { begin_request("DELETE", $2); end_request(); free($2); }
    | DELETE STRING '{' { begin_request("DELETE", $2); } request_items '}'
      { end_request(); free($2); }
    | POST STRING ';'
      { begin_request("POST", $2); end_request(); free($2); }
    | POST STRING '{' { begin_request("POST", $2); } request_items '}'
      { end_request(); free($2); }
    | PUT STRING ';'
      { begin_request("PUT", $2); end_request(); free($2); }
    | PUT STRING '{' { begin_request("PUT", $2); } request_items '}'
      { end_request(); free($2); }
    ;

request_items
    : request_item
    | request_items request_item
    ;

request_item
    : BODY '=' STRING ';' { set_request_body($3); free($3); }
    | HEADER STRING '=' STRING ';' { add_request_header($2, $4); free($2); free($4); }
    | BODY '=' NUMBER { input_error(yytext, "expected STRING after 'body ='"); }
    ;

assertion
    : EXPECT STATUS '=' NUMBER
      { emit_status_assert($4); }
    | EXPECT BODY CONTAINS STRING
      { emit_body_contains($4); free($4); }
    | EXPECT HEADER STRING CONTAINS STRING
      { emit_header_contains($3, $5); free($3); free($5); }
    | EXPECT HEADER STRING '=' STRING
      { emit_header_equals($3, $5); free($3); free($5); }
    | EXPECT STATUS IN NUMBER RANGE NUMBER
      { emit_status_range_assert($4, $6); }
    | EXPECT STATUS '=' STRING
      { input_error(yytext, "expected NUMBER for status"); }
    ;

%%

int main(int argc, char **argv) {
	start_java_file();

	const char *inputPath = "example.test";
	if (argc > 1 && argv[1] && strlen(argv[1]) > 0) {
		inputPath = argv[1];
	}
  
    yyin = fopen(inputPath, "r");
    if (!yyin) {
    	perror("Failed to open input file");
    	fprintf(stderr, "Input path: %s\n", inputPath);
    	fprintf(stderr, "Failed to create Java test file.\n");
    	exit(EXIT_FAILURE);
    }
    yylineno = 1;
    yyparse();
    fclose(yyin);
  
    printf("Java test file generated successfully.\n");
  
    return 0;
}

void yyerror(const char *s) {
  fprintf(stderr, "Syntax Error at line %d: %s near '%s'\n", yylineno, s, yytext);
	fprintf(stderr, "Failed to create Java test file.\n");
	exit(EXIT_FAILURE);
}

void input_error(const char *s, const char *errMessage) {
  fprintf(stderr, "Line %d: %s\n", yylineno, errMessage);
  fprintf(stderr, "Failed to create Java test file.\n");
  exit(EXIT_FAILURE);
}