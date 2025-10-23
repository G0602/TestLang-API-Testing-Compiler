#include "CodeGen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static FILE *out;
static VarEntry vars[MAX_VARS];
static int var_count = 0;

void start_java_file() {
    out = fopen("GeneratedTests.java", "w");
    fprintf(out,
        "import org.junit.jupiter.api.*;\n"
        "import static org.junit.jupiter.api.Assertions.*;\n"
        "import java.net.http.*; import java.net.*;\n"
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
}

void add_default_header(const char *k, const char *v) {
    fprintf(out,"   static { DEFAULT_HEADERS.put(%s,%s); }\n", k, v);
}

void define_var(const char *name, const char *value) {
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

void emit_request(const char *method, const char *path) {
    char *subst_path = substitute_vars(path);
    fprintf(out,
        "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + %s))\n"
        "            .timeout(Duration.ofSeconds(10))\n"
        "            .%s();\n"
        "        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());\n"
        "        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));\n",
        subst_path, method);
    free(subst_path);
}

void emit_postput(const char *method, const char *path, const char *body) {
    char *subst_path = substitute_vars(path);
    char *subst_body = substitute_vars(body);
    fprintf(out,
        "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + %s))\n"
        "            .timeout(Duration.ofSeconds(10))\n"
        "            .%s(HttpRequest.BodyPublishers.ofString(%s));\n"
        "        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());\n"
        "        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));\n",
        subst_path, method, subst_body);
    free(subst_path);
    free(subst_body);
}

void emit_status_assert(int code) {
    fprintf(out,"        assertEquals(%d, resp.statusCode());\n", code);
}

void emit_body_contains(const char *substr) {
    fprintf(out,"        assertTrue(resp.body().contains(%s));\n", substr);
}

void emit_header_contains(const char *name, const char *substr) {
    fprintf(out,
        "        String hv = resp.headers().firstValue(%s).orElse(\"\");\n"
        "        assertTrue(hv.contains(%s));\n",
        name, substr);
}

void emit_header_equals(const char *key, const char *value) {
    fprintf(out,
        "    assertEquals(%s, resp.headers().firstValue(%s).orElse(\"\"));\n",
        value, key);
}

// Substitute $varname with actual values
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