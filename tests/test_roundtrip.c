/**
 * @file test_roundtrip.c
 * @brief Roundtrip tests: JSON -> BSON -> JSON
 */

#include <stdio.h>
#include <string.h>
#include <jbson/jbson.h>

static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) do { tests_run++; printf("  %s... ", name); } while(0)
#define PASS() do { tests_passed++; printf("PASS\n"); } while(0)
#define FAIL(msg) printf("FAIL: %s\n", msg)
#define ASSERT(cond, msg) if (!(cond)) { FAIL(msg); return; }

/**
 * Perform roundtrip test: JSON -> BSON -> JSON
 * Checks that the result contains expected substrings.
 */
static void roundtrip_test(const char* name, const char* json, 
                           const char** expected, size_t expected_count) {
    TEST(name);
    
    /* JSON -> BSON */
    jbson_result_t bson = jbson_json_to_bson(json, 0, NULL);
    ASSERT(bson.error == JBSON_OK, jbson_error_string(bson.error));
    
    /* BSON -> JSON */
    jbson_result_t result = jbson_bson_to_json(bson.data, bson.size, NULL);
    ASSERT(result.error == JBSON_OK, jbson_error_string(result.error));
    
    /* Verify expected content */
    for (size_t i = 0; i < expected_count; i++) {
        if (strstr((char*)result.data, expected[i]) == NULL) {
            printf("missing: %s in: %s\n", expected[i], (char*)result.data);
            jbson_free(bson.data);
            jbson_free(result.data);
            return;
        }
    }
    
    jbson_free(bson.data);
    jbson_free(result.data);
    PASS();
}

/*============================================================================
 * Test Cases
 *===========================================================================*/

static void test_simple_object(void) {
    const char* expected[] = {"\"name\"", "\"Alice\""};
    roundtrip_test("Simple object", 
                   "{\"name\":\"Alice\"}", 
                   expected, 2);
}

static void test_numbers(void) {
    const char* expected[] = {"\"int\"", "42", "\"float\"", "3.14"};
    roundtrip_test("Numbers",
                   "{\"int\":42,\"float\":3.14}",
                   expected, 4);
}

static void test_boolean_null(void) {
    const char* expected[] = {"true", "false", "null"};
    roundtrip_test("Boolean and null",
                   "{\"t\":true,\"f\":false,\"n\":null}",
                   expected, 3);
}

static void test_nested(void) {
    const char* expected[] = {"\"outer\"", "\"inner\"", "\"deep\""};
    roundtrip_test("Nested objects",
                   "{\"outer\":{\"inner\":{\"deep\":1}}}",
                   expected, 3);
}

static void test_array(void) {
    const char* expected[] = {"[", "]", "1", "2", "3"};
    roundtrip_test("Array",
                   "{\"arr\":[1,2,3]}",
                   expected, 5);
}

static void test_mixed_array(void) {
    const char* expected[] = {"\"str\"", "42", "true", "null"};
    roundtrip_test("Mixed array",
                   "{\"mixed\":[\"str\",42,true,null]}",
                   expected, 4);
}

static void test_unicode(void) {
    const char* expected[] = {"\"text\"", "Hello"};
    roundtrip_test("Unicode",
                   "{\"text\":\"Hello \\u4e16\\u754c\"}",
                   expected, 2);
}

static void test_escapes(void) {
    const char* expected[] = {"\\n", "\\t"};
    roundtrip_test("Escape sequences",
                   "{\"text\":\"line1\\nline2\\ttab\"}",
                   expected, 2);
}

static void test_large_integer(void) {
    const char* expected[] = {"9999999999"};
    roundtrip_test("Large integer (int64)",
                   "{\"big\":9999999999}",
                   expected, 1);
}

static void test_negative_numbers(void) {
    const char* expected[] = {"-42", "-3.14"};
    roundtrip_test("Negative numbers",
                   "{\"neg_int\":-42,\"neg_float\":-3.14}",
                   expected, 2);
}

/*============================================================================
 * Main
 *===========================================================================*/

int main(void) {
    printf("Roundtrip Tests (JSON -> BSON -> JSON)\n");
    printf("======================================\n");
    
    test_simple_object();
    test_numbers();
    test_boolean_null();
    test_nested();
    test_array();
    test_mixed_array();
    test_unicode();
    test_escapes();
    test_large_integer();
    test_negative_numbers();
    
    printf("\n");
    printf("Results: %d/%d tests passed\n", tests_passed, tests_run);
    
    return (tests_passed == tests_run) ? 0 : 1;
}
