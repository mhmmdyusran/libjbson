# libjbson

<p align="center">
  <strong>🔄 Bidirectional JSON ⇄ BSON Conversion Library</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C-11-blue?style=flat-square" alt="C11">
  <img src="https://img.shields.io/badge/C%2B%2B-20-blue?style=flat-square" alt="C++20">
  <img src="https://img.shields.io/badge/License-MIT-green?style=flat-square" alt="MIT License">
  <img src="https://img.shields.io/badge/Version-1.0.0-orange?style=flat-square" alt="Version">
</p>

---

## ✨ Features

- **Pure C11 Core** — No external dependencies, maximum portability
- **C++20 Wrapper** — Modern API with RAII and `Result<T>` type
- **Bidirectional** — JSON → BSON and BSON → JSON conversion
- **Memory Safe** — Heap allocation with explicit cleanup
- **Extended JSON** — Full support for BSON-specific types

---

## 🚀 Quick Start

### C Example

```c
#include <jbson/jbson.h>

int main(void) {
    // JSON → BSON
    jbson_result_t bson = jbson_json_to_bson("{\"name\": \"Alice\"}", 0, NULL);
    if (bson.error == JBSON_OK) {
        printf("BSON size: %zu bytes\n", bson.size);
        jbson_free(bson.data);
    }
    return 0;
}
```

### C++20 Example

```cpp
#include <jbson/jbson.hpp>

int main() {
    auto bson = jbson::json_to_bson(R"({"name": "Bob"})");
    if (bson) {
        std::cout << "Size: " << bson->size() << " bytes\n";
    }
    return 0;  // Memory auto-freed (RAII)
}
```

---

## 📦 Building

You can build libjbson using either **Makefile** or **CMake**.

### Option 1: Makefile (Recommended)

```bash
# Build all
make all

# Build and run tests
make run-tests

# Available targets
make lib        # Build libraries only
make tests      # Build tests only
make examples   # Build examples only
make clean      # Clean build
make help       # Show all targets
```

**Output:**
| File | Description |
|------|-------------|
| `build/lib/libjbson.a` | Static library |
| `build/lib/libjbson.dll` | Shared library (Windows) |
| `build/bin/test_*.exe` | Test executables |
| `build/bin/basic_usage.exe` | C example |
| `build/bin/cpp_example.exe` | C++ example |

### Option 2: CMake

```bash
# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure

# Install (optional)
cmake --install build --prefix /usr/local
```

**CMake Options:**
| Option | Default | Description |
|--------|---------|-------------|
| `JBSON_BUILD_SHARED` | ON | Build shared library |
| `JBSON_BUILD_STATIC` | ON | Build static library |
| `JBSON_BUILD_TESTS` | ON | Build unit tests |
| `JBSON_BUILD_EXAMPLES` | ON | Build examples |
| `JBSON_ENABLE_CXX` | ON | Enable C++20 wrapper |

---

## 📖 API Reference

### Core Functions

```c
// Convert JSON string to BSON document
jbson_result_t jbson_json_to_bson(const char* json, size_t len, const jbson_json_options_t* opts);

// Convert BSON document to JSON string
jbson_result_t jbson_bson_to_json(const uint8_t* bson, size_t len, const jbson_bson_options_t* opts);

// Validate JSON syntax
jbson_error_t jbson_validate_json(const char* json, size_t len, size_t* error_offset);

// Validate BSON structure
jbson_error_t jbson_validate_bson(const uint8_t* bson, size_t len, size_t* error_offset);

// Free allocated memory
void jbson_free(void* ptr);

// Get library version
const char* jbson_version(void);
```

### Result Structure

```c
typedef struct jbson_result {
    uint8_t*      data;         // Output buffer (NULL on error)
    size_t        size;         // Output size in bytes
    jbson_error_t error;        // Error code (JBSON_OK on success)
    size_t        error_offset; // Byte offset where error occurred
} jbson_result_t;
```

### Error Codes

| Error | Description |
|-------|-------------|
| `JBSON_OK` | Success |
| `JBSON_ERR_NOMEM` | Memory allocation failed |
| `JBSON_ERR_JSON_INVALID` | Invalid JSON syntax |
| `JBSON_ERR_JSON_UNTERMINATED` | Unterminated string |
| `JBSON_ERR_JSON_DEPTH` | Nesting too deep |
| `JBSON_ERR_BSON_INVALID` | Invalid BSON structure |
| `JBSON_ERR_BSON_TRUNCATED` | Truncated BSON data |

### Conversion Options

```c
// JSON → BSON options
jbson_json_options_t opts = jbson_json_options_default();
opts.max_depth = 64;              // Max nesting depth
opts.allow_comments = true;       // Allow // and /* */ comments
opts.allow_trailing_comma = true; // Allow trailing commas

// BSON → JSON options
jbson_bson_options_t opts = jbson_bson_options_default();
opts.pretty_print = true;         // Enable pretty printing
opts.indent_size = 4;             // Spaces per indent
```

---

## 🔄 Type Mapping

| JSON | BSON | Type Code |
|------|------|-----------|
| `null` | Null | 0x0A |
| `true`/`false` | Boolean | 0x08 |
| integer | Int32/Int64 | 0x10/0x12 |
| float | Double | 0x01 |
| `"string"` | String | 0x02 |
| `[array]` | Array | 0x04 |
| `{object}` | Document | 0x03 |

---

## 📁 Project Structure

```
libjbson/
├── include/jbson/
│   ├── jbson.h          # Main C API
│   ├── jbson_types.h    # BSON type definitions
│   ├── jbson_error.h    # Error codes
│   └── jbson.hpp        # C++20 wrapper
├── src/
│   ├── jbson.c          # API implementation
│   └── core/
│       ├── json_parser.c   # JSON → BSON
│       ├── bson_parser.c   # BSON → JSON
│       └── jbson_mem.c     # Memory management
├── tests/               # Unit tests
├── examples/            # Usage examples
├── docs/                # Documentation
├── Makefile             # Make build system
├── CMakeLists.txt       # CMake build system
└── README.md
```

---

## 🧪 Testing

```bash
# Using Makefile
make run-tests

# Using CMake
ctest --test-dir build

# Expected output:
# JSON to BSON Tests:   9/9 passed
# BSON to JSON Tests:   7/7 passed
# Roundtrip Tests:     10/10 passed
# C++ Wrapper Tests:    9/9 passed
# All tests passed!
```

---

## 📚 Documentation

Complete API documentation is available in the `docs/` folder:

- [API Reference](docs/API.md) - Complete function reference
- [Examples](examples/) - Usage examples in C and C++
- [BSON Specification](https://bsonspec.org/spec.html) - Official BSON spec

---

## 🤝 Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

---

## 📄 License

MIT License - see [LICENSE](LICENSE)
