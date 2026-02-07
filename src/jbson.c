/**
 * @file jbson.c
 * @brief Main API implementation for libjbson
 */

#include "jbson/jbson.h"
#include "core/jbson_internal.h"
#include "core/json_parser.h"
#include "core/bson_parser.h"
#include <string.h>

/*============================================================================
 * VERSION
 *===========================================================================*/

const char* jbson_version(void) {
    return JBSON_VERSION_STRING;
}

void jbson_version_numbers(int* major, int* minor, int* patch) {
    if (major) *major = JBSON_VERSION_MAJOR;
    if (minor) *minor = JBSON_VERSION_MINOR;
    if (patch) *patch = JBSON_VERSION_PATCH;
}

/*============================================================================
 * DEFAULT OPTIONS
 *===========================================================================*/

jbson_json_options_t jbson_json_options_default(void) {
    jbson_json_options_t opts;
    opts.max_depth = JBSON_MAX_DEPTH;
    opts.max_string_len = JBSON_MAX_STRING_LEN;
    opts.allow_comments = false;
    opts.allow_trailing_comma = false;
    opts.allow_nan_inf = false;
    return opts;
}

jbson_bson_options_t jbson_bson_options_default(void) {
    jbson_bson_options_t opts;
    opts.relaxed_mode = false;
    opts.pretty_print = false;
    opts.indent_size = 2;
    opts.escape_unicode = false;
    return opts;
}

/*============================================================================
 * JSON TO BSON CONVERSION
 *===========================================================================*/

jbson_result_t jbson_json_to_bson(
    const char*                 json,
    size_t                      json_len,
    const jbson_json_options_t* options)
{
    jbson_result_t result;
    memset(&result, 0, sizeof(result));
    
    /* Validate input */
    if (!json) {
        result.error = JBSON_ERR_NULL_PARAM;
        return result;
    }
    
    /* Initialize parser */
    json_parser_t parser;
    json_parser_init(&parser, json, json_len, options);
    
    /* Initialize output buffer */
    jbson_buffer_t buffer;
    jbson_buffer_init(&buffer);
    
    /* Parse JSON and build BSON */
    jbson_error_t err = json_parse_to_bson(&parser, &buffer);
    
    if (err != JBSON_OK) {
        jbson_buffer_free(&buffer);
        result.error = err;
        result.error_offset = parser.error_offset;
        return result;
    }
    
    /* Success: transfer buffer ownership to result */
    result.data = jbson_buffer_release(&buffer, &result.size);
    result.error = JBSON_OK;
    return result;
}

/*============================================================================
 * BSON TO JSON CONVERSION
 *===========================================================================*/

jbson_result_t jbson_bson_to_json(
    const uint8_t*              bson,
    size_t                      bson_len,
    const jbson_bson_options_t* options)
{
    jbson_result_t result;
    memset(&result, 0, sizeof(result));
    
    /* Validate input */
    if (!bson) {
        result.error = JBSON_ERR_NULL_PARAM;
        return result;
    }
    
    if (bson_len < JBSON_MIN_BSON_SIZE) {
        result.error = JBSON_ERR_BSON_SIZE;
        return result;
    }
    
    /* Initialize parser */
    bson_parser_t parser;
    bson_parser_init(&parser, bson, bson_len);
    
    /* Initialize output buffer */
    jbson_buffer_t buffer;
    jbson_buffer_init(&buffer);
    
    /* Parse BSON and build JSON */
    jbson_error_t err = bson_parse_to_json(&parser, &buffer, options);
    
    if (err != JBSON_OK) {
        jbson_buffer_free(&buffer);
        result.error = err;
        result.error_offset = parser.error_offset;
        return result;
    }
    
    /* Success: transfer buffer ownership to result */
    result.data = jbson_buffer_release(&buffer, &result.size);
    result.error = JBSON_OK;
    return result;
}

/*============================================================================
 * VALIDATION
 *===========================================================================*/

jbson_error_t jbson_validate_json(
    const char* json,
    size_t      json_len,
    size_t*     error_offset)
{
    if (!json) {
        if (error_offset) *error_offset = 0;
        return JBSON_ERR_NULL_PARAM;
    }
    
    json_parser_t parser;
    json_parser_init(&parser, json, json_len, NULL);
    
    /* Tokenize entire input to validate syntax */
    while (json_parser_next_token(&parser)) {
        if (parser.token_type == JSON_TOKEN_EOF) {
            break;
        }
        if (parser.token_type == JSON_TOKEN_ERROR) {
            if (error_offset) *error_offset = parser.error_offset;
            return parser.error;
        }
    }
    
    if (parser.error != JBSON_OK) {
        if (error_offset) *error_offset = parser.error_offset;
        return parser.error;
    }
    
    return JBSON_OK;
}

jbson_error_t jbson_validate_bson(
    const uint8_t* bson,
    size_t         bson_len,
    size_t*        error_offset)
{
    if (!bson) {
        if (error_offset) *error_offset = 0;
        return JBSON_ERR_NULL_PARAM;
    }
    
    bson_parser_t parser;
    bson_parser_init(&parser, bson, bson_len);
    
    jbson_error_t err = bson_parser_validate(&parser);
    if (err != JBSON_OK) {
        if (error_offset) *error_offset = parser.error_offset;
        return err;
    }
    
    return JBSON_OK;
}
