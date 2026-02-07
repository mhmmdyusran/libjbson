# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2024-02-08

### Added

- **Core C11 Library**
  - `jbson_json_to_bson()` - Convert JSON string to BSON document
  - `jbson_bson_to_json()` - Convert BSON document to JSON string
  - `jbson_validate_json()` - Validate JSON syntax
  - `jbson_validate_bson()` - Validate BSON structure
  - Custom allocator support via `jbson_set_allocator()`

- **C++20 Wrapper**
  - RAII `Buffer` class for automatic memory management
  - `Result<T>` type for error handling (alternative to std::expected)
  - `jbson::json_to_bson()` and `jbson::bson_to_json()` functions
  - `JsonOptions` and `BsonOptions` structs with designated initializers

- **JSON Parser Features**
  - Full JSON specification compliance
  - Unicode escape sequence support (`\uXXXX`)
  - Configurable nesting depth limit
  - Optional comment support (`//` and `/* */`)
  - Optional trailing comma support

- **BSON Parser Features**
  - All standard BSON types supported
  - Extended JSON output for BSON-specific types
  - Pretty print option with configurable indentation
  - Relaxed Extended JSON mode

- **Build System**
  - Makefile with targets: `all`, `lib`, `tests`, `examples`, `run-tests`, `clean`
  - Static library (`libjbson.a`)
  - Shared library (`libjbson.dll` / `libjbson.so`)

- **Documentation**
  - Complete README with API reference
  - Contributing guidelines
  - MIT License
  - Usage examples in C and C++

- **Testing**
  - 35 unit tests covering all functionality
  - JSON to BSON conversion tests
  - BSON to JSON conversion tests
  - Roundtrip tests
  - C++ wrapper tests

### Supported BSON Types

| Type | Code | JSON Representation |
|------|------|---------------------|
| Double | 0x01 | Number |
| String | 0x02 | String |
| Document | 0x03 | Object |
| Array | 0x04 | Array |
| Binary | 0x05 | Extended JSON `$binary` |
| ObjectId | 0x07 | Extended JSON `$oid` |
| Boolean | 0x08 | true/false |
| DateTime | 0x09 | Extended JSON `$date` |
| Null | 0x0A | null |
| Int32 | 0x10 | Number |
| Int64 | 0x12 | Number or Extended JSON `$numberLong` |

---

## [Unreleased]

### Planned

- CMake build system support
- Package manager support (vcpkg, Conan)
- JavaScript binding
- Python binding
