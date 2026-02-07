/**
 * @file basic_usage.c
 * @brief Basic usage example for libjbson C API
 */

#include <stdio.h>
#include <string.h>
#include <jbson/jbson.h>

/** Print BSON as hex dump */
static void print_hex(const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        printf("%02x ", data[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (len % 16 != 0) printf("\n");
}

int main(void) {
    printf("libjbson %s - Basic Usage Example\n", jbson_version());
    printf("=========================================\n\n");
    
    /*------------------------------------------------------------------------
     * Example 1: JSON to BSON
     *-----------------------------------------------------------------------*/
    printf("1. JSON to BSON Conversion\n");
    printf("--------------------------\n");
    
    const char* json = "{"
        "\"name\": \"Alice\","
        "\"age\": 30,"
        "\"active\": true,"
        "\"scores\": [95, 87, 92],"
        "\"address\": {"
            "\"city\": \"Jakarta\","
            "\"zip\": \"12345\""
        "}"
    "}";
    
    printf("Input JSON:\n%s\n\n", json);
    
    jbson_result_t bson_result = jbson_json_to_bson(json, 0, NULL);
    
    if (bson_result.error != JBSON_OK) {
        fprintf(stderr, "ERROR: %s at offset %zu\n",
                jbson_error_string(bson_result.error),
                bson_result.error_offset);
        return 1;
    }
    
    printf("BSON output (%zu bytes):\n", bson_result.size);
    print_hex(bson_result.data, bson_result.size);
    printf("\n");
    
    /*------------------------------------------------------------------------
     * Example 2: BSON to JSON (roundtrip)
     *-----------------------------------------------------------------------*/
    printf("2. BSON to JSON Conversion (Roundtrip)\n");
    printf("--------------------------------------\n");
    
    /* Convert back to JSON with pretty printing */
    jbson_bson_options_t opts = jbson_bson_options_default();
    opts.pretty_print = true;
    opts.indent_size = 2;
    
    jbson_result_t json_result = jbson_bson_to_json(
        bson_result.data, bson_result.size, &opts);
    
    if (json_result.error != JBSON_OK) {
        fprintf(stderr, "ERROR: %s at offset %zu\n",
                jbson_error_string(json_result.error),
                json_result.error_offset);
        jbson_free(bson_result.data);
        return 1;
    }
    
    printf("Output JSON:\n%s\n\n", (char*)json_result.data);
    
    /*------------------------------------------------------------------------
     * Cleanup
     *-----------------------------------------------------------------------*/
    jbson_free(bson_result.data);
    jbson_free(json_result.data);
    
    printf("SUCCESS: Conversion completed!\n");
    return 0;
}
