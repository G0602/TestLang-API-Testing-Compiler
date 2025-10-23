# TestLang++ - HTTP API Testing DSL

A Domain-Specific Language (DSL) for writing HTTP API tests that compiles to JUnit 5 tests using Java 11+ HttpClient.

## 📋 Prerequisites

- **Flex** (lexer generator)
- **Bison** (parser generator)
- **GCC** (C compiler)
- **Java 11+** (for running tests)
- **JUnit 5** (for test execution)
- **Maven** (for backend and dependencies)

## 🚀 Quick Start

### Step 1: Build the Parser

```bash
# Generate lexer
flex lexer.l

# Generate parser
bison -d parser.y

# Compile the parser
gcc -o testlangpp parser.tab.c lex.yy.c CodeGen.c -lfl
```

### Step 2: Run the Backend (Optional - for testing)

If you have the reference Spring Boot backend:

```bash
cd backend-demo
mvn clean package
java -jar target/testlang-demo-0.0.1-SNAPSHOT.jar
```

The server will run on `http://localhost:8080`

### Step 3: Generate Tests from DSL

```bash
# This reads JunitTests.test and generates GeneratedTests.java
./testlangpp
```

Expected output: `Java test file generated successfully.`

### Step 4: Compile the Generated Tests

```bash
# Make sure JUnit 5 jars are in classpath
javac -cp ".:junit-platform-console-standalone-1.9.3.jar" GeneratedTests.java
```

### Step 5: Run the Tests

```bash
# Run with JUnit 5
java -jar junit-platform-console-standalone-1.9.3.jar \
  --class-path . \
  --scan-class-path \
  --include-classname "GeneratedTests"
```

## 📝 DSL Syntax

### Config Block (Optional)
```
config {
  base_url = "http://localhost:8080";
  header "Content-Type" = "application/json";
}
```

### Variables
```
let user = "admin";
let id = 42;
```

### Test Blocks
```
test TestName {
  GET "/api/endpoint";
  expect status = 200;
  expect body contains "expected text";
}
```

### HTTP Methods
- **GET** `"/path";`
- **DELETE** `"/path";`
- **POST** `"/path" { body = "..."; }`
- **PUT** `"/path" { body = "..."; }`

### Assertions
- `expect status = 200;`
- `expect body contains "substring";`
- `expect header "Key" = "Value";`
- `expect header "Key" contains "substring";`

### Variable Substitution
Use `$varname` in strings and paths:
```
GET "/api/users/$id";
body = "{ \"username\": \"$user\" }";
```

## 📂 Project Structure

```
.
├── lexer.l              # Flex lexer specification
├── parser.y             # Bison parser specification
├── CodeGen.c            # Java code generation logic
├── CodeGen.h            # Code generation header
├── JunitTests.test      # Example DSL test file
├── GeneratedTests.java  # Generated JUnit 5 tests
├── testlangpp           # Compiled parser executable
└── README.md            # This file
```

## 🧪 Example Test File

See `JunitTests.test` for complete examples including:
- Login test with POST request
- Get user test with variable substitution
- Update user test with PUT request and multiple assertions

## 🔧 Troubleshooting

### "Failed to open input file"
- Make sure `JunitTests.test` exists in the current directory

### Compilation errors in GeneratedTests.java
- Verify JUnit 5 is in your classpath
- Check that Java 11+ is installed: `java -version`

### Parser syntax errors
- Check your `.test` file against the syntax examples
- Error messages show line numbers for debugging

### Tests fail to connect
- Ensure the backend is running on the configured `base_url`
- Check network connectivity and port availability

## 📊 Features Implemented

✅ Config block with base_url and default headers  
✅ Variable declarations (string and integer)  
✅ All HTTP methods (GET, POST, PUT, DELETE)  
✅ Request bodies for POST/PUT  
✅ Status code assertions  
✅ Body contains assertions  
✅ Header equals and contains assertions  
✅ Variable substitution in paths and bodies  
✅ Line-numbered error messages  
✅ Clean JUnit 5 code generation  

## 🎓 Assignment Details

- **Course**: SE2062
- **Type**: Individual take-home assignment
- **Duration**: 3 weeks
- **Deadline**: 25th October 2025

## 📄 License

Academic project for educational purposes.
