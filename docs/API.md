# libjbson API Reference

Complete API documentation for the libjbson library.

---

## Table of Contents

- [Header Files](#header-files)
- [Core Functions](#core-functions)
- [Result and Error Types](#result-and-error-types)
- [Options](#options)
- [Memory Management](#memory-management)
- [Utilities](#utilities)
- [C++ Wrapper](#c-wrapper)

---

## Header Files

| Header | Description |
|--------|-------------|
| `<jbson/jbson.h>` | Main C API (includes all C headers) |
| `<jbson/jbson_types.h>` | BSON type constants |
| `<jbson/jbson_error.h>` | Error codes |
| `<jbson/jbson.hpp>` | C++20 wrapper |

---

## Core Functions

### jbson_json_to_bson

Convert JSON string to BSON document.

```c
jbson_result_t jbson_json_to_bson(
    const char*                 json,      // JSON input string
    size_t                      json_len,  // Length (0 = auto-detect)
    const jbson_json_options_t* options    // Options (NULL = defaults)
);
```

**Returns:** `jbson_result_t` with BSON data on success, error info on failure.

**Example:**
```c
jbson_result_t result = jbson_json_to_bson("{\"key\": \"value\"}", 0, NULL);
if (result.error == JBSON_OK) {
    // Use result.data (size: result.size)
    jbson_free(result.data);
}
```

---

### jbson_bson_to_json

Convert BSON document to JSON string.

```c
jbson_result_t jbson_bson_to_json(
    const uint8_t*              bson,      // BSON input data
    size_t                      bson_len,  // BSON data length
    const jbson_bson_options_t* options    // Options (NULL = defaults)
);
```

**Returns:** `jbson_result_t` with null-terminated JSON string on success.

**Example:**
```c
jbson_result_t result = jbson_bson_to_json(bson_data, bson_size, NULL);
if (result.error == JBSON_OK) {
    printf("JSON: %s\n", (char*)result.data);
    jbson_free(result.data);
}
```

---

### jbson_validate_json

Validate JSON syntax without conversion.

```c
jbson_error_t jbson_validate_json(
    const char* json,          // JSON string to validate
    size_t      json_len,      // Length (0 = auto-detect)
    size_t*     error_offset   // Output: error position
);
```

**Returns:** `JBSON_OK` if valid, error code otherwise.

---

### jbson_validate_bson

Validate BSON structure without conversion.

```c
jbson_error_t jbson_validate_bson(
    const uint8_t* bson,          // BSON data to validate
    size_t         bson_len,      // Data length
    size_t*        error_offset   // Output: error position
);
```

**Returns:** `JBSON_OK` if valid, error code otherwise.

---

## Result and Error Types

### jbson_result_t

Result structure returned by conversion functions.

```c
typedef struct jbson_result {
    uint8_t*      data;         // Output buffer (heap-allocated, NULL on error)
    size_t        size;         // Size of output in bytes
    jbson_error_t error;        // Error code (JBSON_OK on success)
    size_t        error_offset; // Byte offset where error occurred
} jbson_result_t;
```

> **Important:** Caller must free `result.data` using `jbson_free()`.

---

### jbson_error_t

Error codes enumeration.

| Code | Value | Description |
|------|-------|-------------|
| `JBSON_OK` | 0 | Success |
| `JBSON_ERR_NOMEM` | 1 | Memory allocation failed |
| `JBSON_ERR_BUFFER_TOO_SMALL` | 2 | Buffer too small |
| `JBSON_ERR_JSON_INVALID` | 10 | Invalid JSON character |
| `JBSON_ERR_JSON_UNEXPECTED` | 11 | Unexpected token |
| `JBSON_ERR_JSON_UNTERMINATED` | 12 | Unterminated string |
| `JBSON_ERR_JSON_NUMBER` | 13 | Invalid number format |
| `JBSON_ERR_JSON_ESCAPE` | 14 | Invalid escape sequence |
| `JBSON_ERR_JSON_UTF8` | 15 | Invalid UTF-8 |
| `JBSON_ERR_JSON_DEPTH` | 16 | Nesting too deep |
| `JBSON_ERR_JSON_KEY` | 17 | Invalid object key |
| `JBSON_ERR_JSON_EMPTY` | 18 | Empty input |
| `JBSON_ERR_JSON_TRAILING` | 19 | Trailing content |
| `JBSON_ERR_BSON_INVALID` | 30 | Invalid BSON structure |
| `JBSON_ERR_BSON_SIZE` | 31 | Invalid document size |
| `JBSON_ERR_BSON_TYPE` | 32 | Unknown BSON type |
| `JBSON_ERR_BSON_TRUNCATED` | 33 | Truncated data |
| `JBSON_ERR_NULL_PARAM` | 50 | NULL parameter |

### jbson_error_string

Get human-readable error message.

```c
const char* jbson_error_string(jbson_error_t error);
```

---

## Options

### jbson_json_options_t

Options for JSON to BSON conversion.

```c
typedef struct jbson_json_options {
    size_t max_depth;           // Max nesting depth (default: 128)
    size_t max_string_len;      // Max string length (default: 16MB)
    bool   allow_comments;      // Allow // and /* */ comments
    bool   allow_trailing_comma;// Allow trailing commas
    bool   allow_nan_inf;       // Allow NaN and Infinity
} jbson_json_options_t;
```

**Get defaults:**
```c
jbson_json_options_t opts = jbson_json_options_default();
```

---

### jbson_bson_options_t

Options for BSON to JSON conversion.

```c
typedef struct jbson_bson_options {
    bool   relaxed_mode;   // Use relaxed Extended JSON
    bool   pretty_print;   // Enable pretty printing
    size_t indent_size;    // Spaces per indent level (default: 2)
    bool   escape_unicode; // Escape non-ASCII characters
} jbson_bson_options_t;
```

**Get defaults:**
```c
jbson_bson_options_t opts = jbson_bson_options_default();
```

---

## Memory Management

### jbson_free

Free memory allocated by the library.

```c
void jbson_free(void* ptr);
```

**Usage:**
```c
jbson_result_t result = jbson_json_to_bson(...);
// Use result.data
jbson_free(result.data);  // Always free!
```

---

### jbson_set_allocator

Set custom memory allocator.

```c
void jbson_set_allocator(
    void* (*malloc_fn)(size_t),
    void* (*realloc_fn)(void*, size_t),
    void  (*free_fn)(void*)
);
```

**Example:**
```c
jbson_set_allocator(my_malloc, my_realloc, my_free);
```

---

## Utilities

### jbson_version

Get library version string.

```c
const char* jbson_version(void);
// Returns: "1.0.0"
```

### jbson_version_numbers

Get version components.

```c
void jbson_version_numbers(int* major, int* minor, int* patch);
```

---

## C++ Wrapper

### Namespace: jbson

All C++ API is in the `jbson` namespace.

### jbson::json_to_bson

```cpp
jbson::Result<jbson::Buffer> json_to_bson(
    std::string_view json,
    const JsonOptions& opts = {}
);
```

### jbson::bson_to_json

```cpp
jbson::Result<jbson::Buffer> bson_to_json(
    std::span<const uint8_t> bson,
    const BsonOptions& opts = {}
);
```

### jbson::Buffer

RAII wrapper for conversion results.

```cpp
class Buffer {
public:
    std::span<const uint8_t> span() const;   // Get data as span
    std::string_view as_string() const;      // Get as string (for JSON)
    size_t size() const;                     // Get size
    bool empty() const;                      // Check if empty
    uint8_t* release();                      // Release ownership
};
```

### jbson::Result<T>

Result type for error handling.

```cpp
template<typename T>
class Result {
public:
    bool has_value() const;          // Check success
    T& value();                      // Get value
    T* operator->();                 // Access value
    ErrorInfo error() const;         // Get error info
    explicit operator bool() const;  // Boolean conversion
};
```

### Example

```cpp
#include <jbson/jbson.hpp>

auto result = jbson::json_to_bson(R"({"test": 123})");
if (result) {
    std::cout << "Size: " << result->size() << '\n';
    
    auto json = jbson::bson_to_json(result->span(), {.pretty_print = true});
    if (json) {
        std::cout << json->as_string() << '\n';
    }
}
```

---

## BSON Type Constants

Defined in `<jbson/jbson_types.h>`:

| Constant | Value | Description |
|----------|-------|-------------|
| `JBSON_BSON_DOUBLE` | 0x01 | 64-bit float |
| `JBSON_BSON_STRING` | 0x02 | UTF-8 string |
| `JBSON_BSON_DOCUMENT` | 0x03 | Embedded document |
| `JBSON_BSON_ARRAY` | 0x04 | Array |
| `JBSON_BSON_BINARY` | 0x05 | Binary data |
| `JBSON_BSON_OBJECTID` | 0x07 | ObjectId |
| `JBSON_BSON_BOOL` | 0x08 | Boolean |
| `JBSON_BSON_DATETIME` | 0x09 | UTC datetime |
| `JBSON_BSON_NULL` | 0x0A | Null value |
| `JBSON_BSON_INT32` | 0x10 | 32-bit integer |
| `JBSON_BSON_INT64` | 0x12 | 64-bit integer |
