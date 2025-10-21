#include "CodeGen.h"
#include <stdio.h>

static FILE *out;

void start_java_file() {
    out = fopen("GeneratedTests.java", "w");
    fprintf(out,
        "import org.junit.jupiter.api.*;\n"
        "import static org.junit.jupiter.api.Assertions.*;\n"
        "import java.net.http.*; import java.net.*; import java.time.Duration;\n"
        "import java.nio.charset.StandardCharsets; import java.util.*;\n\n"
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
}

void define_var_num(const char *name, int num) {
    fprintf(out,"   static int %s = %d;\n", name, num);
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
    fprintf(out,
        "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + %s))\n"
        "            .timeout(Duration.ofSeconds(10))\n"
        "            .%s();\n"
        "        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());\n"
        "        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));\n",
        path, method);
}

void emit_postput(const char *method, const char *path, const char *body) {
    fprintf(out,
        "        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + %s))\n"
        "            .timeout(Duration.ofSeconds(10))\n"
        "            .%s(HttpRequest.BodyPublishers.ofString(%s));\n"
        "        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());\n"
        "        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));\n",
        path, method, body);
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