#ifndef SUBFUNCTIONS_H
#define SUBFUNCTIONS_H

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
void begin_request(const char *method, const char *path);
void add_request_header(const char *k, const char *v);
void set_request_body(const char *body);
void end_request();
void emit_status_assert(int code);
void emit_status_range_assert(int min, int max);
void emit_body_contains(const char *substr);
void emit_header_contains(const char *name, const char *substr);
void emit_header_equals(const char *key, const char *value);
char* substitute_vars(const char *input);

#endif