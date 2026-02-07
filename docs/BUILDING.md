# Building libjbson

This guide covers both build systems: Makefile and CMake.

---

## Requirements

- **C Compiler:** GCC, Clang, or MSVC with C11 support
- **C++ Compiler:** (Optional) G++, Clang++, or MSVC with C++20 support
- **Build Tool:** GNU Make or CMake 3.16+

---

## Option 1: Makefile

The Makefile provides a simple and fast build experience.

### Basic Build

```bash
# Build everything (library + tests + examples)
make all

# Or just the library
make lib
```

### Available Targets

| Target | Description |
|--------|-------------|
| `make all` | Build library, tests, and examples |
| `make lib` | Build static and shared libraries |
| `make static` | Build static library only |
| `make shared` | Build shared library only |
| `make tests` | Build test executables |
| `make examples` | Build example programs |
| `make run-tests` | Build and run all tests |
| `make clean` | Remove build directory |
| `make help` | Show available targets |

### Output Files

```
build/
├── lib/
│   ├── libjbson.a      # Static library
│   └── libjbson.dll    # Shared library (Windows)
│   └── libjbson.so     # Shared library (Linux)
└── bin/
    ├── test_*.exe      # Test executables
    ├── basic_usage.exe # C example
    └── cpp_example.exe # C++ example
```

---

## Option 2: CMake

CMake provides cross-platform build configuration with more options.

### Basic Build

```bash
# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure
```

### Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `JBSON_BUILD_SHARED` | ON | Build shared library (.dll/.so) |
| `JBSON_BUILD_STATIC` | ON | Build static library (.a/.lib) |
| `JBSON_BUILD_TESTS` | ON | Build unit tests |
| `JBSON_BUILD_EXAMPLES` | ON | Build example programs |
| `JBSON_ENABLE_CXX` | ON | Enable C++20 wrapper |

### Example with Options

```bash
# Build static library only, no tests
cmake -B build \
    -DJBSON_BUILD_SHARED=OFF \
    -DJBSON_BUILD_TESTS=OFF \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build
```

### Installation

```bash
cmake --install build --prefix /usr/local
```

This installs:
- Headers to `<prefix>/include/jbson/`
- Libraries to `<prefix>/lib/`
- CMake config to `<prefix>/lib/cmake/jbson/`

### Using in Your CMake Project

```cmake
find_package(jbson REQUIRED)
target_link_libraries(your_app PRIVATE jbson::jbson)
```

---

## Using the Library

### Linking with Makefile

```makefile
CC = gcc
CFLAGS = -std=c11 -Wall -O2
INCLUDES = -I./libjbson/include
LIBS = -L./libjbson/build/lib -ljbson

myapp: main.c
	$(CC) $(CFLAGS) $(INCLUDES) main.c $(LIBS) -o myapp
```

### Linking with CMake

```cmake
add_executable(myapp main.c)
target_include_directories(myapp PRIVATE ${CMAKE_SOURCE_DIR}/libjbson/include)
target_link_libraries(myapp PRIVATE ${CMAKE_SOURCE_DIR}/libjbson/build/lib/libjbson.a)
```

---

## Troubleshooting

### Windows: 'make' not found

Install MinGW-w64 or use CMake instead.

### Linux: Permission denied

```bash
chmod +x build/bin/*
```

### macOS: Library not found

```bash
export DYLD_LIBRARY_PATH=./build/lib:$DYLD_LIBRARY_PATH
```
