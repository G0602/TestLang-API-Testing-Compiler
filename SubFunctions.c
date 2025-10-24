#include "SubFunctions.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static FILE *out;
static VarEntry vars[MAX_VARS];
static int var_count = 0;
static int base_set = 0;

#define MAX_REQ_HEADERS 128
static char *req_method = NULL;
static char *req_path = NULL;
static char *req_body = NULL;
static char *req_header_keys[MAX_REQ_HEADERS];
static char *req_header_vals[MAX_REQ_HEADERS];
static int req_header_count = 0;

static void reset_request_state() {
    if (req_method) { free(req_method); req_method = NULL; }
    if (req_path) { free(req_path); req_path = NULL; }
    if (req_body) { free(req_body); req_body = NULL; }
    for (int i = 0; i < req_header_count; i++) {
        free(req_header_keys[i]);
        free(req_header_vals[i]);
        req_header_keys[i] = req_header_vals[i] = NULL;
    }
    req_header_count = 0;
}

void start_java_file() {
    out = fopen("GeneratedTests.java", "w");
    fprintf(out,
        "import org.junit.jupiter.api.*;\n"
        "import static org.junit.jupiter.api.Assertions.*;\n"
        "import java.net.http.*;\n"
        "import java.net.*;\n"
        "import java.time.Duration;\n"
        "import java.nio.charset.StandardCharsets;\n"
        "import java.util.*;\n\n"
        "public class GeneratedTests {\n"
        "    static String BASE = \"\";\n"
        "    static Map<String,String> DEFAULT_HEADERS = new HashMap<>();\n"
        "    static HttpClient client;\n\n"
        "    @BeforeAll\n"
        "    static void setup() {\n"
        "        client = HttpClient.newHttpClient();\n"
        "    }\n\n"
    );
}

void end_java_file() {
    fprintf(out, "}");
    fclose(out);
}

void set_base_url(const char *url) {
    fprintf(out,"   static { BASE = %s; }\n", url);
    base_set = 1;
}

void add_default_header(const char *k, const char *v) {
    fprintf(out,"   static { DEFAULT_HEADERS.put(%s,%s); }\n", k, v);
}

void define_var(const char *name, const char *value) {
    // Enforce unique variable names per spec
    for (int i = 0; i < var_count; i++) {
        if (strcmp(vars[i].name, name) == 0) {
            fprintf(stderr, "Duplicate variable '%s' declared.\n", name);
            fprintf(stderr, "Failed to create Java test file.\n");
            exit(EXIT_FAILURE);
        }
    }
    fprintf(out,"   static String %s = %s;\n", name, value);
    if (var_count < MAX_VARS) {
        vars[var_count].name = strdup(name);
        size_t len = strlen(value);
        if (len >= 2 && value[0] == '"' && value[len-1] == '"') {
            vars[var_count].value = malloc(len - 1);
            strncpy(vars[var_count].value, value + 1, len - 2);
            vars[var_count].value[len - 2] = '\0';
        } else {
            vars[var_count].value = strdup(value);
        }
        var_count++;
    }
}

void define_var_num(const char *name, int num) {
    // Enforce unique variable names per spec
    for (int i = 0; i < var_count; i++) {
        if (strcmp(vars[i].name, name) == 0) {
            fprintf(stderr, "Duplicate variable '%s' declared.\n", name);
            fprintf(stderr, "Failed to create Java test file.\n");
            exit(EXIT_FAILURE);
        }
    }
    fprintf(out,"   static int %s = %d;\n", name, num);
    if (var_count < MAX_VARS) {
        vars[var_count].name = strdup(name);
        vars[var_count].value = malloc(20);
        sprintf(vars[var_count].value, "%d", num);
        var_count++;
    }
}

void begin_test(const char *name) {
    fprintf(out,
                "\n"
                "    @Test\n"
                "    void test_%s() throws Exception {\n", name);
}

void end_test() {
    fprintf(out,"    }\n");
}

void begin_request(const char *method, const char *path) {
    reset_request_state();
    req_method = strdup(method);
    req_path = strdup(path);
}

void add_request_header(const char *k, const char *v) {
    if (req_header_count < MAX_REQ_HEADERS) {
        req_header_keys[req_header_count] = strdup(k);
        req_header_vals[req_header_count] = strdup(v);
        req_header_count++;
    }
}

void set_request_body(const char *body) {
    if (req_body) { free(req_body); }
    req_body = strdup(body);
}

static int starts_with(const char *s, const char *pfx) {
    return strncmp(s, pfx, strlen(pfx)) == 0;
}

static char* strip_quotes(const char *s) {
    size_t len = strlen(s);
    if (len >= 2 && s[0] == '"' && s[len-1] == '"') {
        char *u = (char*)malloc(len - 1);
        strncpy(u, s + 1, len - 2);
        u[len - 2] = '\0';
        return u;
    }
    return strdup(s);
}

void end_request() {
    char *subst_path = substitute_vars(req_path);
    char *path_unq = strip_quotes(subst_path);

    int is_abs = starts_with(path_unq, "http://") || starts_with(path_unq, "https://");

    // Enforce: if base_url not set and path starts with '/', paths must be absolute URLs per spec
    if (!is_abs && path_unq[0] == '/' && !base_set) {
        fprintf(stderr, "Path '%s' starts with '/' but base_url is not set. Provide absolute URL or define base_url in config.\n", path_unq);
        fprintf(stderr, "Failed to create Java test file.\n");
        free(subst_path);
        free(path_unq);
        reset_request_state();
        exit(EXIT_FAILURE);
    }

    const char *uri_fmt_abs = "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(%s))\n";
    const char *uri_fmt_base = "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + %s))\n";

    if (is_abs) {
        fprintf(out, uri_fmt_abs, subst_path);
    } else if (path_unq[0] == '/') {
        fprintf(out, uri_fmt_base, subst_path);
    } else {
        fprintf(out, uri_fmt_abs, subst_path);
    }

    fprintf(out, "            .timeout(Duration.ofSeconds(10))\n");

    int has_body = (req_body != NULL);
    if (has_body) {
        char *subst_body = substitute_vars(req_body);
        if (strcmp(req_method, "POST") == 0) {
            fprintf(out, "            .POST(HttpRequest.BodyPublishers.ofString(%s));\n", subst_body);
        } else if (strcmp(req_method, "PUT") == 0) {
            fprintf(out, "            .PUT(HttpRequest.BodyPublishers.ofString(%s));\n", subst_body);
        } else if (strcmp(req_method, "GET") == 0) {
            fprintf(out, "            .GET();\n");
        } else if (strcmp(req_method, "DELETE") == 0) {
            fprintf(out, "            .DELETE();\n");
        } else {
            fprintf(out, "            .method(\"%s\", HttpRequest.BodyPublishers.ofString(%s));\n", req_method, subst_body);
        }
        free(subst_body);
    } else {
        if (strcmp(req_method, "GET") == 0) {
            fprintf(out, "            .GET();\n");
        } else if (strcmp(req_method, "DELETE") == 0) {
            fprintf(out, "            .DELETE();\n");
        } else if (strcmp(req_method, "POST") == 0 || strcmp(req_method, "PUT") == 0) {
            fprintf(out, "            .method(\"%s\", HttpRequest.BodyPublishers.noBody());\n", req_method);
        } else {
            fprintf(out, "            .method(\"%s\", HttpRequest.BodyPublishers.noBody());\n", req_method);
        }
    }

    fprintf(out, "        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());\n");

    for (int i = 0; i < req_header_count; i++) {
        char *kv = substitute_vars(req_header_vals[i]);
        fprintf(out, "        b.setHeader(%s, %s);\n", req_header_keys[i], kv);
        free(kv);
    }

    fprintf(out, "        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));\n");

    free(subst_path);
    free(path_unq);
    reset_request_state();
}

void emit_status_assert(int code) {
    fprintf(out,"        assertEquals(%d, resp.statusCode());\n", code);
}

void emit_status_range_assert(int min, int max) {
    fprintf(out, "        assertTrue(resp.statusCode() >= %d && resp.statusCode() <= %d, "
                 "\"Expected status code between %d and %d, but was \" + resp.statusCode());\n",
                 min, max, min, max);
}

void emit_body_contains(const char *substr) {
    char *s = substitute_vars(substr);
    fprintf(out,"        assertTrue(resp.body().contains(%s));\n", s);
    free(s);
}

void emit_header_contains(const char *name, const char *substr) {
    char *sv = substitute_vars(substr);
    fprintf(out,
        "        String hv = resp.headers().firstValue(%s).orElse(\"\");\n"
        "        assertTrue(hv.contains(%s));\n",
        name, sv);
    free(sv);
}

void emit_header_equals(const char *key, const char *value) {
    char *sv = substitute_vars(value);
    fprintf(out,
    "        assertEquals(%s, resp.headers().firstValue(%s).orElse(\"\"));\n",
        sv, key);
    free(sv);
}

char* substitute_vars(const char *input) {
    size_t len = strlen(input);
    char *unquoted = NULL;
    int is_quoted = 0;
    
    if (len >= 2 && input[0] == '"' && input[len-1] == '"') {
        unquoted = malloc(len - 1);
        strncpy(unquoted, input + 1, len - 2);
        unquoted[len - 2] = '\0';
        is_quoted = 1;
    } else {
        unquoted = strdup(input);
    }
    
    char *result = malloc(strlen(unquoted) * 2 + 256);
    result[0] = '\0';
    
    char *p = unquoted;
    char *start = unquoted;
    
    while (*p) {
        if (*p == '$') {
            strncat(result, start, p - start);
            p++; 
            char *varstart = p;
            while (*p && ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || 
                          (*p >= '0' && *p <= '9') || *p == '_')) {
                p++;
            }
            
            if (p > varstart) {
                size_t varlen = p - varstart;
                char varname[100];
                strncpy(varname, varstart, varlen);
                varname[varlen] = '\0';
                
                int found = 0;
                for (int i = 0; i < var_count; i++) {
                    if (strcmp(vars[i].name, varname) == 0) {
                        strcat(result, vars[i].value);
                        found = 1;
                        break;
                    }
                }
                
                if (!found) {
                    strcat(result, "$");
                    strncat(result, varname, varlen);
                }
            }
            start = p;
        } else {
            p++;
        }
    }
    
    strcat(result, start);
    
    if (is_quoted) {
        char *quoted = malloc(strlen(result) + 3);
        sprintf(quoted, "\"%s\"", result);
        free(result);
        free(unquoted);
        return quoted;
    }
    
    free(unquoted);
    return result;
}