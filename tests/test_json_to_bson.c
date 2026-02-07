/**
 * @file test_json_to_bson.c
 * @brief Unit tests for JSON to BSON conversion
 */

#include <stdio.h>
#include <string.h>
#include <jbson/jbson.h>

static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    do { \
        tests_run++; \
        printf("  %s... ", name); \
    } while(0)

#define PASS() \
    do { \
        tests_passed++; \
        printf("PASS\n"); \
    } while(0)

#define FAIL(msg) \
    do { \
        printf("FAIL: %s\n", msg); \
    } while(0)

#define ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            FAIL(msg); \
            return; \
        } \
    } while(0)

/*============================================================================
 * Test Cases
 *===========================================================================*/

static void test_empty_object(void) {
    TEST("Empty object");
    
    jbson_result_t r = jbson_json_to_bson("{}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(r.data != NULL, "data is NULL");
    ASSERT(r.size == 5, "size should be 5 for empty doc");
    
    /* Verify BSON structure: size(4) + null(1) */
    ASSERT(r.data[0] == 5 && r.data[1] == 0 && r.data[2] == 0 && r.data[3] == 0,
           "invalid size bytes");
    ASSERT(r.data[4] == 0x00, "missing null terminator");
    
    jbson_free(r.data);
    PASS();
}

static void test_string_value(void) {
    TEST("String value");
    
    jbson_result_t r = jbson_json_to_bson("{\"key\":\"value\"}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(r.data != NULL, "data is NULL");
    ASSERT(r.size > 5, "data too small");
    
    /* Check type byte is string (0x02) */
    ASSERT(r.data[4] == 0x02, "expected string type");
    
    jbson_free(r.data);
    PASS();
}

static void test_integer_values(void) {
    TEST("Integer values");
    
    /* Small integer -> int32 */
    jbson_result_t r1 = jbson_json_to_bson("{\"n\":42}", 0, NULL);
    ASSERT(r1.error == JBSON_OK, jbson_error_string(r1.error));
    ASSERT(r1.data[4] == 0x10, "expected int32 type");
    jbson_free(r1.data);
    
    /* Large integer -> int64 */
    jbson_result_t r2 = jbson_json_to_bson("{\"n\":9999999999}", 0, NULL);
    ASSERT(r2.error == JBSON_OK, jbson_error_string(r2.error));
    ASSERT(r2.data[4] == 0x12, "expected int64 type");
    jbson_free(r2.data);
    
    PASS();
}

static void test_boolean_null(void) {
    TEST("Boolean and null");
    
    jbson_result_t r = jbson_json_to_bson("{\"t\":true,\"f\":false,\"n\":null}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    
    /* Find types in the BSON - they're after the keys */
    int found_bool = 0, found_null = 0;
    for (size_t i = 4; i < r.size - 1; i++) {
        if (r.data[i] == 0x08) found_bool++;
        if (r.data[i] == 0x0A) found_null++;
    }
    ASSERT(found_bool == 2, "expected 2 booleans");
    ASSERT(found_null == 1, "expected 1 null");
    
    jbson_free(r.data);
    PASS();
}

static void test_nested_object(void) {
    TEST("Nested object");
    
    jbson_result_t r = jbson_json_to_bson("{\"outer\":{\"inner\":1}}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(r.data[4] == 0x03, "expected document type");
    
    jbson_free(r.data);
    PASS();
}

static void test_array(void) {
    TEST("Array");
    
    jbson_result_t r = jbson_json_to_bson("{\"arr\":[1,2,3]}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(r.data[4] == 0x04, "expected array type");
    
    jbson_free(r.data);
    PASS();
}

static void test_unicode_escape(void) {
    TEST("Unicode escape sequences");
    
    jbson_result_t r = jbson_json_to_bson("{\"emoji\":\"\\u0048\\u0069\"}", 0, NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    
    jbson_free(r.data);
    PASS();
}

static void test_invalid_json(void) {
    TEST("Invalid JSON error");
    
    jbson_result_t r = jbson_json_to_bson("{invalid}", 0, NULL);
    ASSERT(r.error != JBSON_OK, "should fail");
    ASSERT(r.data == NULL, "data should be NULL on error");
    
    PASS();
}

static void test_null_input(void) {
    TEST("NULL input error");
    
    jbson_result_t r = jbson_json_to_bson(NULL, 0, NULL);
    ASSERT(r.error == JBSON_ERR_NULL_PARAM, "expected null param error");
    
    PASS();
}

/*============================================================================
 * Main
 *===========================================================================*/

int main(void) {
    printf("JSON to BSON Tests\n");
    printf("==================\n");
    
    test_empty_object();
    test_string_value();
    test_integer_values();
    test_boolean_null();
    test_nested_object();
    test_array();
    test_unicode_escape();
    test_invalid_json();
    test_null_input();
    
    printf("\n");
    printf("Results: %d/%d tests passed\n", tests_passed, tests_run);
    
    return (tests_passed == tests_run) ? 0 : 1;
}
