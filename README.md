# TestLang++ – Backend API Testing DSL
## SE2062 Programming Principles Assignment

> **Author:** [Your Name] | **Registration Number:** [Your Registration Number]  
> **Submission Date:** October 25, 2025

---

## 📋 Table of Contents

1. [Overview](#-overview)
2. [Features Implemented](#-features-implemented)
3. [Prerequisites](#-prerequisites)
4. [Project Structure](#-project-structure)
5. [Building the Parser](#-building-the-parser)
6. [Generating JUnit Tests](#-generating-junit-tests)
7. [Running the Generated Tests](#-running-the-generated-tests)
8. [Error Handling & Validation](#-error-handling--validation)
9. [Example DSL Usage](#-example-dsl-usage)
10. [Submission Checklist](#-submission-checklist)
11. [Known Issues & Limitations](#-known-issues--limitations)

---

## 🎯 Overview

This project implements **TestLang++**, a Domain-Specific Language (DSL) for HTTP API testing. The DSL allows developers to write declarative test specifications in `.test` files, which are then compiled into executable JUnit 5 tests using Java 11+ `HttpClient`.

The implementation uses:
- **Flex** (lexical analyzer generator) for tokenization
- **Bison** (parser generator) for syntax analysis and AST construction
- **C code generation** to produce idiomatic JUnit 5 test classes

---

## ✨ Features Implemented

### Core Requirements
✅ **Language Constructs**
- `config` block with `base_url` and default headers
- `let` variables (strings and integers) with `$variable` substitution
- `test` blocks generating individual `@Test` methods
- HTTP methods: `GET`, `POST`, `PUT`, `DELETE`
- Request customization: headers and body
- Assertions: status code, header equality/contains, body contains

✅ **Error Detection** (All 4 required cases)
- Identifier cannot start with digit: `let 2a = "x";`
- Body must be a string: `POST "/x" { body = 123; }`
- Status must be integer: `expect status = "200";`
- Missing semicolon detection: `GET "/x" expect status = 200;`

✅ **Additional Validations**
- Duplicate variable name detection
- Base URL requirement enforcement for relative paths
- Unterminated string detection

### Optional Extras Implemented (+10 Bonus)
✅ **Triple-quoted multiline strings** for request bodies
```test
body = """
{
  "username": "$user",
  "password": "1234"
}
""";
```

✅ **Range status check**
```test
expect status in 200..299;
```

---

## 📚 Prerequisites

### Required Tools

| Tool | Version | Purpose |
|------|---------|---------|
| **Flex** | 2.6+ | Lexical analysis |
| **Bison** | 3.0+ | Parser generation |
| **GCC** | 7.0+ | C compiler |
| **Java JDK** | 11+ | Running generated tests |
| **JUnit 5** | 1.10+ | Test framework |

### Installation (Ubuntu/WSL)

```bash
# Update package manager
sudo apt update

# Install build tools
sudo apt install -y flex bison gcc

# Install Java 17 (or Java 11+)
sudo apt install -y openjdk-17-jdk

# Verify installations
flex --version
bison --version
gcc --version
javac -version
```

### Download JUnit 5 Console Launcher

```bash
wget -O junit-platform-console-standalone.jar \
  https://repo1.maven.org/maven2/org/junit/platform/junit-platform-console-standalone/1.10.2/junit-platform-console-standalone-1.10.2.jar
```

> **Windows Users:** Use WSL (Windows Subsystem for Linux) for building the parser. Java compilation can be done in either WSL or PowerShell. When using PowerShell classpath, use `;` as separator instead of `:`.

---

## 📁 Project Structure

```
Assignment/
├── lexer.l                          # Flex lexer specification
├── parser.y                         # Bison parser grammar
├── SubFunctions.h                   # Code generation interface
├── SubFunctions.c                   # Code generation implementation
├── example.test                     # Sample DSL test file (3 tests)
├── GeneratedTests.java              # Generated JUnit 5 output
├── README.md                        # This file
└── ERROR_DETECTION_TESTS.md         # Error validation documentation
```

### Key Files Description

| File | Description | Lines of Code |
|------|-------------|---------------|
| `lexer.l` | Tokenizes DSL keywords, strings, numbers, operators. Handles triple-quoted strings and comments. | ~95 |
| `parser.y` | Defines grammar rules, builds AST, calls code generation functions. Includes error productions. | ~180 |
| `SubFunctions.c` | Generates Java code: imports, class structure, test methods, HTTP requests, assertions. | ~325 |
| `example.test` | Demonstrates all DSL features: config, variables, GET/POST/PUT, assertions. | ~65 |

---

## 🔨 Building the Parser

### Step 1: Generate Parser and Lexer

```bash
# Navigate to project directory
cd /path/to/Assignment

# Generate parser (creates parser.tab.c and parser.tab.h)
bison -d -o parser.tab.c parser.y

# Generate lexer (creates lex.yy.c)
flex -o lex.yy.c lexer.l
```

### Step 2: Compile to Executable

```bash
# Compile all C files and link with Flex library
gcc -o testlang parser.tab.c lex.yy.c SubFunctions.c -lfl

# Verify compilation
ls -lh testlang
```

**Expected output:** Executable `testlang` created (~50KB)

---

## 🚀 Generating JUnit Tests

### Basic Usage

```bash
# Generate tests from default file (example.test)
./testlang

# Generate tests from specific file
./testlang mytest.test
```

### Success Output

```
Java test file generated successfully.
```

**Result:** `GeneratedTests.java` created in the current directory.

### Error Output Example

```
Line 7: expected NUMBER for status
Failed to create Java test file.
```

---

## ▶️ Running the Generated Tests

### Prerequisites
1. A running backend API (default: `http://localhost:8081`)
2. JUnit 5 Console Launcher JAR in the current directory

### Compile Generated Tests

**Linux/macOS/WSL:**
```bash
javac -cp .:junit-platform-console-standalone.jar GeneratedTests.java
```

**Windows PowerShell:**
```powershell
javac -cp .;junit-platform-console-standalone.jar GeneratedTests.java
```

### Run Tests

**Linux/macOS/WSL:**
```bash
java -jar junit-platform-console-standalone.jar \
  --class-path . \
  --scan-class-path
```

**Windows PowerShell:**
```powershell
java -jar .\junit-platform-console-standalone.jar `
  --class-path . `
  --scan-class-path
```

### Expected Output

```
╷
├─ JUnit Jupiter ✔
│  └─ GeneratedTests ✔
│     ├─ test_Health() ✔
│     ├─ test_Login() ✔
│     └─ test_UpdateProfile() ✔
└─ JUnit Vintage ✔

Test run finished after 1234 ms
[         3 tests successful      ]
```

---

## 🛡️ Error Handling & Validation

The parser detects and reports the following errors with clear, line-numbered messages:

### 1. Invalid Identifier After `let`

**Invalid Code:**
```test
let 2a = "x";
```

**Error Message:**
```
Line 5: expected IDENT after 'let'
Failed to create Java test file.
```

### 2. Body Must Be String

**Invalid Code:**
```test
POST "/api/login" {
  body = 123;
}
```

**Error Message:**
```
Line 7: expected STRING after 'body ='
Failed to create Java test file.
```

### 3. Status Must Be Integer

**Invalid Code:**
```test
expect status = "200";
```

**Error Message:**
```
Line 7: expected NUMBER for status
Failed to create Java test file.
```

### 4. Missing Semicolon After Request

**Invalid Code:**
```test
GET "/api/health"
expect status = 200;
```

**Error Message:**
```
Syntax Error at line 7: syntax error near 'expect'
Failed to create Java test file.
```

### Additional Validations

**Duplicate Variables:**
```test
let id = 1;
let id = 2;  // Error: Duplicate variable 'id' declared.
```

**Missing Base URL:**
```test
// No config block
test T {
  GET "/api/users";  // Error: Path starts with '/' but base_url is not set.
}
```

---

## 📝 Example DSL Usage

### Complete Example (`example.test`)

```test
config {
  base_url = "http://localhost:8081";
  header "Content-Type" = "application/json";
}

// Variable definitions
let email = "user@example.com";
let password = "pass";
let accessToken = "eyJhbGciOiJIUzI1NiJ9...";

// Test 1: Health Check
test Health {
  GET "/api/auth/health";
  expect status = 200;
  expect body contains "OK";
}

// Test 2: User Login
test Login {
  POST "/api/auth/login" {
    body = """
{
  "email": "$email",
  "password": "$password"
}
""";
  }
  expect status = 200;
  expect header "Content-Type" contains "json";
  expect body contains "\"accessToken\":";
  expect body contains "\"refreshToken\":";
}

// Test 3: Update Profile
test UpdateProfile {
  PUT "/api/profile" {
    header "Authorization" = "Bearer $accessToken";
    header "Content-Type" = "application/json";
    body = """
{
  "firstName":"max",
  "lastName":"well",
  "phone":"0712345678",
  "address":"Colombo"
}
""";
  }
  expect status = 200;
  expect header "Content-Type" contains "json";
  expect body contains "\"firstName\":\"max\"";
  expect body contains "\"phone\":\"0712345678\"";
}
```

### Generated Java Test (Excerpt)

```java
public class GeneratedTests {
    static String BASE = "http://localhost:8081";
    static Map<String,String> DEFAULT_HEADERS = new HashMap<>();
    static HttpClient client;

    @BeforeAll
    static void setup() {
        client = HttpClient.newHttpClient();
    }

    @Test
    void test_Login() throws Exception {
        HttpRequest.Builder b = HttpRequest.newBuilder(URI.create(BASE + "/api/auth/login"))
            .timeout(Duration.ofSeconds(10))
            .POST(HttpRequest.BodyPublishers.ofString("{\n  \"email\": \"user@example.com\",\n  \"password\": \"pass\"\n}\n"));
        for (var e: DEFAULT_HEADERS.entrySet()) b.header(e.getKey(), e.getValue());
        HttpResponse<String> resp = client.send(b.build(), HttpResponse.BodyHandlers.ofString(StandardCharsets.UTF_8));

        assertEquals(200, resp.statusCode());
        String hv = resp.headers().firstValue("Content-Type").orElse("");
        assertTrue(hv.contains("json"));
        assertTrue(resp.body().contains("\"accessToken\":"));
        assertTrue(resp.body().contains("\"refreshToken\":"));
    }
}
```

---

## ✅ Submission Checklist

Before submission, ensure your folder contains:

- [ ] **Source Files**
  - [ ] `lexer.l` (Flex lexer specification)
  - [ ] `parser.y` (Bison parser grammar)
  - [ ] `SubFunctions.h` (Code generation header)
  - [ ] `SubFunctions.c` (Code generation implementation)

- [ ] **Test Files**
  - [ ] `example.test` (≥2 tests covering GET & POST minimum)
  - [ ] `GeneratedTests.java` (generated output from `example.test`)

- [ ] **Documentation**
  - [ ] `README.md` (this file)
  - [ ] `ERROR_DETECTION_TESTS.md` (optional: error validation proof)

- [ ] **Demo Video** (≤3 minutes)
  - [ ] Show DSL file content
  - [ ] Run parser: `./testlang example.test`
  - [ ] Compile generated tests
  - [ ] Run JUnit tests showing pass/fail
  - [ ] Demonstrate one invalid input with error message

- [ ] **Folder Structure**
  - [ ] Rename folder to: `[YourRegNo]_[YourName]`
  - [ ] Example: `IT20123456_JohnDoe`

---

## ⚠️ Known Issues & Limitations

### Out of Scope (As Per Assignment)
- ❌ No JSON parsing/JSONPath support
- ❌ No loops, conditionals, or macros
- ❌ No retry logic or per-request custom timeouts
- ❌ No response variable capture/assignment
- ❌ No test suite organization (single file → single class)

### Design Decisions
- **Fixed timeout:** All HTTP requests use a 10-second timeout (hard-coded in Java)
- **Single output file:** All tests compile into one `GeneratedTests.java` class
- **String variable storage:** Variables stored as strings; integer variables converted to strings for substitution
- **Base URL requirement:** Relative paths (starting with `/`) require `base_url` in config

### Platform Compatibility
- **Building:** Requires Unix-like environment (Linux/macOS/WSL)
- **Running tests:** Cross-platform (Java works on Windows/Linux/macOS)
- **Line endings:** Ensure `.test` files use Unix line endings (LF) if editing on Windows

---

## 📞 Support & Questions

For questions or issues related to this submission:
- **Email:** [your.email@example.com]
- **Student ID:** [YourRegNo]
- **Module:** SE2062 - Programming Principles

---

## 📄 License & Academic Integrity

This project was developed as part of the SE2062 Programming Principles module at SLIIT.

**Academic Integrity Declaration:**
- All code is original work unless explicitly cited
- AI tools were used only for learning concepts, not for generating core logic
- All references and inspirations are documented

---

**End of README** | *Last Updated: October 26, 2025*
