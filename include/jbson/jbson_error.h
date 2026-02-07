#ifndef JBSON_ERROR_H
#define JBSON_ERROR_H

/**
 * @file jbson_error.h
 * @brief Error codes and error handling for libjbson
 */

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * ERROR CODES
 *===========================================================================*/

/**
 * Error codes returned by libjbson functions.
 * 
 * Error ranges:
 *   0       : Success
 *   1-9     : Memory errors
 *   10-29   : JSON parsing errors
 *   30-49   : BSON parsing errors
 *   50-69   : Conversion errors
 *   70-79   : Parameter errors
 */
typedef enum jbson_error {
    JBSON_OK                    = 0,    /**< Success */
    
    /* Memory errors (1-9) */
    JBSON_ERR_NOMEM             = 1,    /**< Memory allocation failed */
    JBSON_ERR_BUFFER_TOO_SMALL  = 2,    /**< Buffer size insufficient */
    
    /* JSON parsing errors (10-29) */
    JBSON_ERR_JSON_INVALID      = 10,   /**< Invalid JSON syntax */
    JBSON_ERR_JSON_UNEXPECTED   = 11,   /**< Unexpected character/token */
    JBSON_ERR_JSON_UNTERMINATED = 12,   /**< Unterminated string/array/object */
    JBSON_ERR_JSON_NUMBER       = 13,   /**< Invalid number format */
    JBSON_ERR_JSON_ESCAPE       = 14,   /**< Invalid escape sequence */
    JBSON_ERR_JSON_UTF8         = 15,   /**< Invalid UTF-8 encoding */
    JBSON_ERR_JSON_DEPTH        = 16,   /**< Nesting depth exceeded */
    JBSON_ERR_JSON_KEY          = 17,   /**< Invalid object key */
    JBSON_ERR_JSON_EMPTY        = 18,   /**< Empty input */
    JBSON_ERR_JSON_TRAILING     = 19,   /**< Trailing content after value */
    
    /* BSON parsing errors (30-49) */
    JBSON_ERR_BSON_INVALID      = 30,   /**< Invalid BSON structure */
    JBSON_ERR_BSON_SIZE         = 31,   /**< Invalid document size */
    JBSON_ERR_BSON_TYPE         = 32,   /**< Unknown/unsupported BSON type */
    JBSON_ERR_BSON_TRUNCATED    = 33,   /**< Unexpected end of data */
    JBSON_ERR_BSON_CSTRING      = 34,   /**< Invalid C-string (missing null) */
    JBSON_ERR_BSON_KEY          = 35,   /**< Invalid element key */
    
    /* Conversion errors (50-69) */
    JBSON_ERR_OVERFLOW          = 50,   /**< Numeric overflow */
    JBSON_ERR_UNSUPPORTED       = 51,   /**< Unsupported type for conversion */
    
    /* Parameter errors (70-79) */
    JBSON_ERR_NULL_PARAM        = 70,   /**< NULL pointer passed */
    JBSON_ERR_INVALID_PARAM     = 71    /**< Invalid parameter value */
    
} jbson_error_t;

/*============================================================================
 * ERROR STRING FUNCTION
 *===========================================================================*/

/**
 * Get human-readable error message for error code.
 * 
 * @param error  Error code
 * @return       Static string describing the error (never NULL)
 */
const char* jbson_error_string(jbson_error_t error);

#ifdef __cplusplus
}
#endif

#endif /* JBSON_ERROR_H */
