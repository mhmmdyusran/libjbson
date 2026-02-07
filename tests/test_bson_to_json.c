/**
 * @file test_bson_to_json.c
 * @brief Unit tests for BSON to JSON conversion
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

/*============================================================================
 * Test BSON Documents
 *===========================================================================*/

/* Empty document: {} */
static const uint8_t bson_empty[] = {
    0x05, 0x00, 0x00, 0x00,  /* size = 5 */
    0x00                      /* null terminator */
};

/* {"key": "value"} - total 20 bytes */
static const uint8_t bson_string[] = {
    0x14, 0x00, 0x00, 0x00,  /* size = 20 (0x14) */
    0x02,                     /* string type */
    'k', 'e', 'y', 0x00,     /* key "key" */
    0x06, 0x00, 0x00, 0x00,  /* string length = 6 (incl null) */
    'v', 'a', 'l', 'u', 'e', 0x00,  /* string value */
    0x00                      /* null terminator */
};

/* {"n": 42} */
static const uint8_t bson_int32[] = {
    0x0C, 0x00, 0x00, 0x00,  /* size = 12 */
    0x10,                     /* int32 type */
    'n', 0x00,               /* key "n" */
    0x2A, 0x00, 0x00, 0x00,  /* value = 42 */
    0x00                      /* null terminator */
};

/* {"b": true} */
static const uint8_t bson_bool[] = {
    0x09, 0x00, 0x00, 0x00,  /* size = 9 */
    0x08,                     /* bool type */
    'b', 0x00,               /* key "b" */
    0x01,                    /* true */
    0x00                     /* null terminator */
};

/*============================================================================
 * Test Cases
 *===========================================================================*/

static void test_empty_document(void) {
    TEST("Empty document");
    
    jbson_result_t r = jbson_bson_to_json(bson_empty, sizeof(bson_empty), NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(r.data != NULL, "data is NULL");
    ASSERT(strcmp((char*)r.data, "{}") == 0, "expected {}");
    
    jbson_free(r.data);
    PASS();
}

static void test_string_document(void) {
    TEST("String document");
    
    jbson_result_t r = jbson_bson_to_json(bson_string, sizeof(bson_string), NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(strstr((char*)r.data, "\"key\"") != NULL, "missing key");
    ASSERT(strstr((char*)r.data, "\"value\"") != NULL, "missing value");
    
    jbson_free(r.data);
    PASS();
}

static void test_int32_document(void) {
    TEST("Int32 document");
    
    jbson_result_t r = jbson_bson_to_json(bson_int32, sizeof(bson_int32), NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(strstr((char*)r.data, "42") != NULL, "missing 42");
    
    jbson_free(r.data);
    PASS();
}

static void test_bool_document(void) {
    TEST("Boolean document");
    
    jbson_result_t r = jbson_bson_to_json(bson_bool, sizeof(bson_bool), NULL);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(strstr((char*)r.data, "true") != NULL, "missing true");
    
    jbson_free(r.data);
    PASS();
}

static void test_pretty_print(void) {
    TEST("Pretty print option");
    
    jbson_bson_options_t opts = jbson_bson_options_default();
    opts.pretty_print = true;
    
    jbson_result_t r = jbson_bson_to_json(bson_string, sizeof(bson_string), &opts);
    ASSERT(r.error == JBSON_OK, jbson_error_string(r.error));
    ASSERT(strstr((char*)r.data, "\n") != NULL, "expected newlines");
    
    jbson_free(r.data);
    PASS();
}

static void test_invalid_bson(void) {
    TEST("Invalid BSON error");
    
    uint8_t invalid[] = {0x00, 0x00, 0x00, 0x00, 0x00};
    jbson_result_t r = jbson_bson_to_json(invalid, sizeof(invalid), NULL);
    ASSERT(r.error != JBSON_OK, "should fail");
    
    PASS();
}

static void test_truncated_bson(void) {
    TEST("Truncated BSON error");
    
    jbson_result_t r = jbson_bson_to_json(bson_string, 3, NULL);
    ASSERT(r.error != JBSON_OK, "should fail");
    
    PASS();
}

/*============================================================================
 * Main
 *===========================================================================*/

int main(void) {
    printf("BSON to JSON Tests\n");
    printf("==================\n");
    
    test_empty_document();
    test_string_document();
    test_int32_document();
    test_bool_document();
    test_pretty_print();
    test_invalid_bson();
    test_truncated_bson();
    
    printf("\n");
    printf("Results: %d/%d tests passed\n", tests_passed, tests_run);
    
    return (tests_passed == tests_run) ? 0 : 1;
}
