# libjbson Makefile
# Bidirectional JSON <-> BSON conversion library

#==============================================================================
# Configuration
#==============================================================================

# Compiler settings
CC      = gcc
CXX     = g++
AR      = ar
CFLAGS  = -std=c11 -Wall -Wextra -O2
CXXFLAGS= -std=c++20 -Wall -Wextra -O2
LDFLAGS =

# Directories
SRC_DIR     = src
INCLUDE_DIR = include
BUILD_DIR   = build
OBJ_DIR     = $(BUILD_DIR)/obj
LIB_DIR     = $(BUILD_DIR)/lib
BIN_DIR     = $(BUILD_DIR)/bin
TEST_DIR    = tests
EXAMPLE_DIR = examples

# Include paths
INCLUDES = -I$(INCLUDE_DIR) -I$(SRC_DIR)

# Library name
LIB_NAME    = jbson
STATIC_LIB  = $(LIB_DIR)/lib$(LIB_NAME).a
SHARED_LIB  = $(LIB_DIR)/lib$(LIB_NAME).dll

# Windows/Unix compatibility
ifeq ($(OS),Windows_NT)
    MKDIR = if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
    RM    = if exist "$(subst /,\,$(BUILD_DIR))" rmdir /s /q "$(subst /,\,$(BUILD_DIR))"
    EXE   = .exe
else
    MKDIR = mkdir -p $1
    RM    = rm -rf $(BUILD_DIR)
    EXE   =
endif

#==============================================================================
# Source Files
#==============================================================================

# Core library sources
LIB_SRCS = \
	$(SRC_DIR)/jbson.c \
	$(SRC_DIR)/core/jbson_mem.c \
	$(SRC_DIR)/core/jbson_error.c \
	$(SRC_DIR)/core/json_parser.c \
	$(SRC_DIR)/core/bson_parser.c

# Object files
LIB_OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(LIB_SRCS))

#==============================================================================
# Targets
#==============================================================================

.PHONY: all lib static shared tests examples clean run-tests help dirs

# Default target
all: lib tests examples

# Library targets
lib: static shared

static: $(STATIC_LIB)

shared: $(SHARED_LIB)

# Tests target
tests: $(BIN_DIR)/test_json_to_bson$(EXE) $(BIN_DIR)/test_bson_to_json$(EXE) $(BIN_DIR)/test_roundtrip$(EXE) $(BIN_DIR)/test_cpp_wrapper$(EXE)

# Examples target
examples: $(BIN_DIR)/basic_usage$(EXE) $(BIN_DIR)/cpp_example$(EXE)

# Create directories
dirs:
	@$(call MKDIR,$(OBJ_DIR))
	@$(call MKDIR,$(OBJ_DIR)/core)
	@$(call MKDIR,$(LIB_DIR))
	@$(call MKDIR,$(BIN_DIR))

#==============================================================================
# Build Rules
#==============================================================================

# Compile C source files to object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | dirs
	@echo CC  $<
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Build static library
$(STATIC_LIB): $(LIB_OBJS) | dirs
	@echo AR  $@
	@$(AR) rcs $@ $^

# Build shared library
$(SHARED_LIB): $(LIB_OBJS) | dirs
	@echo LD  $@
	@$(CC) -shared -o $@ $^ $(LDFLAGS)

# Build C test executables
$(BIN_DIR)/test_json_to_bson$(EXE): $(TEST_DIR)/test_json_to_bson.c $(STATIC_LIB) | dirs
	@echo CC  $@
	@$(CC) $(CFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

$(BIN_DIR)/test_bson_to_json$(EXE): $(TEST_DIR)/test_bson_to_json.c $(STATIC_LIB) | dirs
	@echo CC  $@
	@$(CC) $(CFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

$(BIN_DIR)/test_roundtrip$(EXE): $(TEST_DIR)/test_roundtrip.c $(STATIC_LIB) | dirs
	@echo CC  $@
	@$(CC) $(CFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

$(BIN_DIR)/test_cpp_wrapper$(EXE): $(TEST_DIR)/test_cpp_wrapper.cpp $(STATIC_LIB) | dirs
	@echo CXX $@
	@$(CXX) $(CXXFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

# Build example executables
$(BIN_DIR)/basic_usage$(EXE): $(EXAMPLE_DIR)/basic_usage.c $(STATIC_LIB) | dirs
	@echo CC  $@
	@$(CC) $(CFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

$(BIN_DIR)/cpp_example$(EXE): $(EXAMPLE_DIR)/cpp_example.cpp $(STATIC_LIB) | dirs
	@echo CXX $@
	@$(CXX) $(CXXFLAGS) $(INCLUDES) $< -L$(LIB_DIR) -l$(LIB_NAME) -o $@

#==============================================================================
# Test Runner
#==============================================================================

run-tests: tests
	@echo.
	@echo ========================================
	@echo Running Unit Tests
	@echo ========================================
	@echo.
	@$(BIN_DIR)/test_json_to_bson$(EXE)
	@echo.
	@$(BIN_DIR)/test_bson_to_json$(EXE)
	@echo.
	@$(BIN_DIR)/test_roundtrip$(EXE)
	@echo.
	@$(BIN_DIR)/test_cpp_wrapper$(EXE)
	@echo.
	@echo ========================================
	@echo All tests passed!
	@echo ========================================

#==============================================================================
# Clean
#==============================================================================

clean:
	@echo Cleaning build directory...
	@$(RM)

#==============================================================================
# Help
#==============================================================================

help:
	@echo libjbson Makefile
	@echo.
	@echo Targets:
	@echo   all        - Build library, tests, and examples (default)
	@echo   lib        - Build static and shared libraries
	@echo   static     - Build static library only
	@echo   shared     - Build shared library only
	@echo   tests      - Build test executables
	@echo   examples   - Build example executables
	@echo   run-tests  - Build and run all tests
	@echo   clean      - Remove build directory
	@echo   help       - Show this help message
