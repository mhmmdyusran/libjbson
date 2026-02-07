/**
 * @file jbson_error.c
 * @brief Error handling implementation for libjbson
 */

#include "jbson/jbson_error.h"

const char* jbson_error_string(jbson_error_t error) {
    switch (error) {
        case JBSON_OK:
            return "Success";
        
        /* Memory errors */
        case JBSON_ERR_NOMEM:
            return "Memory allocation failed";
        case JBSON_ERR_BUFFER_TOO_SMALL:
            return "Buffer size insufficient";
        
        /* JSON parsing errors */
        case JBSON_ERR_JSON_INVALID:
            return "Invalid JSON syntax";
        case JBSON_ERR_JSON_UNEXPECTED:
            return "Unexpected character or token";
        case JBSON_ERR_JSON_UNTERMINATED:
            return "Unterminated string, array, or object";
        case JBSON_ERR_JSON_NUMBER:
            return "Invalid number format";
        case JBSON_ERR_JSON_ESCAPE:
            return "Invalid escape sequence";
        case JBSON_ERR_JSON_UTF8:
            return "Invalid UTF-8 encoding";
        case JBSON_ERR_JSON_DEPTH:
            return "Maximum nesting depth exceeded";
        case JBSON_ERR_JSON_KEY:
            return "Invalid object key";
        case JBSON_ERR_JSON_EMPTY:
            return "Empty input";
        case JBSON_ERR_JSON_TRAILING:
            return "Trailing content after JSON value";
        
        /* BSON parsing errors */
        case JBSON_ERR_BSON_INVALID:
            return "Invalid BSON structure";
        case JBSON_ERR_BSON_SIZE:
            return "Invalid BSON document size";
        case JBSON_ERR_BSON_TYPE:
            return "Unknown or unsupported BSON type";
        case JBSON_ERR_BSON_TRUNCATED:
            return "Unexpected end of BSON data";
        case JBSON_ERR_BSON_CSTRING:
            return "Invalid C-string in BSON (missing null terminator)";
        case JBSON_ERR_BSON_KEY:
            return "Invalid BSON element key";
        
        /* Conversion errors */
        case JBSON_ERR_OVERFLOW:
            return "Numeric overflow during conversion";
        case JBSON_ERR_UNSUPPORTED:
            return "Unsupported type for conversion";
        
        /* Parameter errors */
        case JBSON_ERR_NULL_PARAM:
            return "NULL pointer passed as parameter";
        case JBSON_ERR_INVALID_PARAM:
            return "Invalid parameter value";
        
        default:
            return "Unknown error";
    }
}
