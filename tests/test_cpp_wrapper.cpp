/**
 * @file test_cpp_wrapper.cpp
 * @brief Unit tests for C++ wrapper
 */

#include <iostream>
#include <jbson/jbson.hpp>

static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) do { tests_run++; std::cout << "  " << name << "... "; } while(0)
#define PASS() do { tests_passed++; std::cout << "PASS\n"; } while(0)
#define FAIL(msg) std::cout << "FAIL: " << msg << "\n"

template<typename T>
bool check(const char* msg, T condition) {
    if (!condition) {
        FAIL(msg);
        return false;
    }
    return true;
}

//============================================================================
// Test Cases
//============================================================================

void test_json_to_bson_success() {
    TEST("json_to_bson success");
    
    auto result = jbson::json_to_bson(R"({"key": "value"})");
    
    if (!check("expected success", result.has_value())) return;
    if (!check("data not empty", !result->empty())) return;
    if (!check("size > 5", result->size() > 5)) return;
    
    PASS();
}

void test_json_to_bson_error() {
    TEST("json_to_bson error");
    
    auto result = jbson::json_to_bson("{invalid}");
    
    if (!check("expected failure", !result.has_value())) return;
    if (!check("has error code", result.error().code != jbson::Error::Ok)) return;
    
    PASS();
}

void test_bson_to_json_success() {
    TEST("bson_to_json success");
    
    auto bson = jbson::json_to_bson(R"({"test": 123})");
    if (!bson) { FAIL("setup failed"); return; }
    
    auto json = jbson::bson_to_json(bson->span());
    
    if (!check("expected success", json.has_value())) return;
    if (!check("contains key", json->as_string().find("test") != std::string::npos)) return;
    if (!check("contains value", json->as_string().find("123") != std::string::npos)) return;
    
    PASS();
}

void test_bson_to_string() {
    TEST("bson_to_string convenience");
    
    auto bson = jbson::json_to_bson(R"({"msg": "hello"})");
    if (!bson) { FAIL("setup failed"); return; }
    
    auto str = jbson::bson_to_string(bson->span());
    
    if (!check("expected success", str.has_value())) return;
    if (!check("is std::string", !str->empty())) return;
    
    PASS();
}

void test_buffer_raii() {
    TEST("Buffer RAII");
    
    {
        auto result = jbson::json_to_bson(R"({})");
        if (!check("created buffer", result.has_value())) return;
        // Buffer should be freed when going out of scope
    }
    // No memory leak if this doesn't crash
    
    PASS();
}

void test_options() {
    TEST("Conversion options");
    
    auto bson = jbson::json_to_bson(R"({"a": 1})");
    if (!bson) { FAIL("setup failed"); return; }
    
    auto json = jbson::bson_to_json(bson->span(), {
        .pretty_print = true,
        .indent_size = 4
    });
    
    if (!check("expected success", json.has_value())) return;
    if (!check("has newlines", json->as_string().find('\n') != std::string::npos)) return;
    
    PASS();
}

void test_validation() {
    TEST("Validation functions");
    
    auto valid = jbson::validate_json(R"({"valid": true})");
    if (!check("valid JSON passes", valid.has_value())) return;
    
    auto invalid = jbson::validate_json("{broken");
    if (!check("invalid JSON fails", !invalid.has_value())) return;
    
    PASS();
}

void test_error_info() {
    TEST("ErrorInfo details");
    
    auto result = jbson::json_to_bson("{\"key\": broken}");
    
    if (!check("expected failure", !result.has_value())) return;
    if (!check("has offset", result.error().offset > 0)) return;
    if (!check("has message", !result.error().message().empty())) return;
    
    PASS();
}

void test_version() {
    TEST("Version info");
    
    auto ver = jbson::version();
    if (!check("version not empty", !ver.empty())) return;
    
    int major = 0, minor = 0, patch = 0;
    jbson::version_numbers(major, minor, patch);
    if (!check("major >= 1", major >= 1)) return;
    
    PASS();
}

//============================================================================
// Main
//============================================================================

int main() {
    std::cout << "C++ Wrapper Tests\n";
    std::cout << "=================\n";
    
    test_json_to_bson_success();
    test_json_to_bson_error();
    test_bson_to_json_success();
    test_bson_to_string();
    test_buffer_raii();
    test_options();
    test_validation();
    test_error_info();
    test_version();
    
    std::cout << "\n";
    std::cout << "Results: " << tests_passed << "/" << tests_run << " tests passed\n";
    
    return (tests_passed == tests_run) ? 0 : 1;
}
