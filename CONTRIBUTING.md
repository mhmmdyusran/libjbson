# Contributing to libjbson

Thank you for your interest in contributing to libjbson! This document provides guidelines and instructions for contributing.

## 📋 Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Development Workflow](#development-workflow)
- [Coding Standards](#coding-standards)
- [Testing](#testing)
- [Pull Request Process](#pull-request-process)

## Code of Conduct

Please be respectful and constructive in all interactions. We welcome contributors of all experience levels.

## Getting Started

### Prerequisites

- GCC/G++ with C11 and C++20 support
- GNU Make
- Git

### Setup

```bash
# Fork and clone the repository
git clone https://github.com/mhmmdyusran/libjbson.git
cd libjbson

# Build the project
make all

# Run tests to verify setup
make run-tests
```

## Development Workflow

1. **Create a branch** for your feature or fix:

   ```bash
   git checkout -b feature/your-feature-name
   ```

2. **Make your changes** following our coding standards

3. **Test your changes**:

   ```bash
   make clean
   make run-tests
   ```

4. **Commit with a clear message**:
   ```bash
   git commit -m "Add: brief description of change"
   ```

## Coding Standards

### C Code (C11)

- Use `snake_case` for functions and variables
- Use `UPPER_CASE` for macros and constants
- Prefix all public symbols with `jbson_`
- Include Doxygen-style comments for public functions

```c
/**
 * @brief Brief description of function
 * @param param_name Description of parameter
 * @return Description of return value
 */
jbson_error_t jbson_function_name(const char* param_name);
```

### C++ Code (C++20)

- Use `snake_case` for functions and variables
- Use `PascalCase` for classes and types
- Use `[[nodiscard]]` for functions returning values that should not be ignored
- Prefer `std::string_view` and `std::span` for non-owning references

### General Guidelines

- Maximum line length: 100 characters
- Use 4 spaces for indentation (no tabs)
- Always check return values and handle errors
- Free all allocated memory

## Testing

### Running Tests

```bash
# Run all tests
make run-tests

# Build tests only
make tests

# Run individual test
./build/bin/test_json_to_bson
```

### Writing Tests

- Add new tests to the `tests/` directory
- Follow the existing test pattern using `TEST()`, `PASS()`, `FAIL()` macros
- Test both success and error cases
- Add edge case tests for boundary conditions

## Pull Request Process

1. **Ensure all tests pass** before submitting

2. **Update documentation** if you've changed APIs

3. **Create a Pull Request** with:
   - Clear title describing the change
   - Description of what and why
   - Reference to any related issues

4. **Respond to feedback** from maintainers

### PR Title Format

- `Add: New feature description`
- `Fix: Bug description`
- `Docs: Documentation update`
- `Refactor: Code improvement`
- `Test: New or updated tests`

## Questions?

If you have questions, please open an issue with the `question` label.

Thank you for contributing! 🎉
