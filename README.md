# libjbson

<p align="center">
  <strong>Bidirectional JSON ⇄ BSON Conversion Library</strong>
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
- **C++20 Wrapper** — Modern ergonomic API with RAII and `Result<T>` type
- **Bidirectional** — JSON → BSON and BSON → JSON conversion
- **Error Codes** — No exceptions, explicit error handling
- **Memory Safe** — Heap allocation with caller-managed cleanup
- **Custom Allocators** — Plug in your own memory management
- **Extended JSON** — Full support for BSON-specific types (ObjectId, Date, Binary, etc.)

---

## 📦 Installation

### Build from Source

```bash
# Clone repository
git clone https://github.com/mhmmdyusran/libjbson.git
cd libjbson

# Build
make all

# Run tests
make run-tests
```

### Output Files

| File                     | Description              |
| ------------------------ | ------------------------ |
| `build/lib/libjbson.a`   | Static library           |
| `build/lib/libjbson.dll` | Shared library (Windows) |
| `build/lib/libjbson.so`  | Shared library (Linux)   |

---

## 🚀 Quick Start

### C API

```c
#include <jbson/jbson.h>

int main(void) {
    // JSON → BSON
    jbson_result_t bson = jbson_json_to_bson("{\"name\": \"Alice\", \"age\": 30}", 0, NULL);
    if (bson.error == JBSON_OK) {
        printf("BSON size: %zu bytes\n", bson.size);

        // BSON → JSON
        jbson_result_t json = jbson_bson_to_json(bson.data, bson.size, NULL);
        if (json.error == JBSON_OK) {
            printf("JSON: %s\n", (char*)json.data);
            jbson_free(json.data);
        }

        jbson_free(bson.data);
    }
    return 0;
}
```

### C++20 API

```cpp
#include <jbson/jbson.hpp>

int main() {
    // JSON → BSON with Result type
    auto bson = jbson::json_to_bson(R"({"name": "Bob", "age": 25})");
    if (!bson) {
        std::cerr << "Error: " << bson.error().message() << '\n';
        return 1;
    }

    std::cout << "BSON size: " << bson->size() << " bytes\n";

    // BSON → JSON with pretty printing
    auto json = jbson::bson_to_json(bson->span(), {.pretty_print = true});
    if (json) {
        std::cout << json->as_string() << '\n';
    }

    return 0;  // Memory automatically freed (RAII)
}
```

---

## 📖 API Reference

### Core Functions

| Function                | Description                          |
| ----------------------- | ------------------------------------ |
| `jbson_json_to_bson()`  | Convert JSON string to BSON document |
| `jbson_bson_to_json()`  | Convert BSON document to JSON string |
| `jbson_validate_json()` | Validate JSON syntax                 |
| `jbson_validate_bson()` | Validate BSON structure              |
| `jbson_free()`          | Free allocated memory                |

### Result Structure

```c
typedef struct jbson_result {
    uint8_t*      data;         // Output buffer (NULL on error)
    size_t        size;         // Output size in bytes
    jbson_error_t error;        // Error code (JBSON_OK on success)
    size_t        error_offset; // Byte offset where error occurred
} jbson_result_t;
```

### Conversion Options

#### JSON to BSON Options

```c
jbson_json_options_t opts = jbson_json_options_default();
opts.max_depth = 64;              // Max nesting depth
opts.allow_comments = true;       // Allow // and /* */ comments
opts.allow_trailing_comma = true; // Allow trailing commas
```

#### BSON to JSON Options

```c
jbson_bson_options_t opts = jbson_bson_options_default();
opts.pretty_print = true;   // Enable pretty printing
opts.indent_size = 4;       // Spaces per indent level
opts.relaxed_mode = true;   // Use relaxed Extended JSON
```

---

## 🔄 Type Mapping

| JSON Type      | BSON Type                    | Notes                |
| -------------- | ---------------------------- | -------------------- |
| `null`         | Null (0x0A)                  |                      |
| `true`/`false` | Boolean (0x08)               |                      |
| integer        | Int32 (0x10) or Int64 (0x12) | Based on value range |
| float          | Double (0x01)                | IEEE 754             |
| `"string"`     | String (0x02)                | UTF-8 encoded        |
| `[array]`      | Array (0x04)                 |                      |
| `{object}`     | Document (0x03)              |                      |

### Extended JSON (BSON → JSON)

BSON-specific types are converted to Extended JSON format:

```json
{
  "$oid": "507f1f77bcf86cd799439011",
  "$date": { "$numberLong": "1234567890000" },
  "$binary": { "base64": "...", "subType": "00" }
}
```

---

## 🛠️ Build Options

### Makefile Targets

```bash
make all        # Build library + tests + examples
make lib        # Build static and shared libraries
make static     # Build static library only
make shared     # Build shared library only
make tests      # Build test executables
make examples   # Build example programs
make run-tests  # Build and run all tests
make clean      # Remove build directory
make help       # Show available targets
```

### Using in Your Project

```makefile
# Your project's Makefile
CC = gcc
CFLAGS = -std=c11 -Wall -O2
INCLUDES = -I./libjbson/include
LIBS = -L./libjbson/build/lib -ljbson

myapp: main.c
	$(CC) $(CFLAGS) $(INCLUDES) main.c $(LIBS) -o myapp
```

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
│   ├── jbson.c          # Main API implementation
│   └── core/
│       ├── json_parser.c   # JSON tokenizer & parser
│       ├── bson_parser.c   # BSON decoder & JSON generator
│       ├── jbson_mem.c     # Memory management
│       └── jbson_error.c   # Error handling
├── tests/               # Unit tests
├── examples/            # Usage examples
├── Makefile             # Build system
├── LICENSE              # MIT License
└── README.md            # This file
```

---

## 🧪 Testing

```bash
# Build and run all tests
make run-tests

# Expected output:
# JSON to BSON Tests:      9/9 passed
# BSON to JSON Tests:      7/7 passed
# Roundtrip Tests:        10/10 passed
# C++ Wrapper Tests:       9/9 passed
# ========================================
# All tests passed!
```

---

## 📝 Examples

See the `examples/` directory for complete examples:

- **basic_usage.c** — C API demonstration
- **cpp_example.cpp** — C++20 API demonstration

---

## 🤝 Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 📚 References

- [BSON Specification](https://bsonspec.org/spec.html)
- [Extended JSON Specification](https://github.com/mongodb/specifications/blob/master/source/extended-json.rst)
- [JSON Specification](https://www.json.org/)
