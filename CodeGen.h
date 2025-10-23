#ifndef CODEGEN_H
#define CODEGEN_H

#define MAX_VARS 100

typedef struct {
    char *name;
    char *value;
} VarEntry;

void start_java_file();
void end_java_file();
void set_base_url(const char *url);
void add_default_header(const char *k, const char *v);
void define_var(const char *name, const char *value);
void define_var_num(const char *name, int num);
void begin_test(const char *name);
void end_test();
void emit_request(const char *method, const char *path);
void emit_postput(const char *method, const char *path, const char *body);
void emit_status_assert(int code);
void emit_body_contains(const char *substr);
void emit_header_contains(const char *name, const char *substr);
void emit_header_equals(const char *key, const char *value);
char* substitute_vars(const char *input);

#endif