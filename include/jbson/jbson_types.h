#ifndef JBSON_TYPES_H
#define JBSON_TYPES_H

/**
 * @file jbson_types.h
 * @brief Type definitions and constants for libjbson
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * BSON TYPE CONSTANTS
 *===========================================================================*/

/** BSON element type bytes as per BSON specification */
typedef enum jbson_bson_type {
    JBSON_BSON_DOUBLE       = 0x01,
    JBSON_BSON_STRING       = 0x02,
    JBSON_BSON_DOCUMENT     = 0x03,
    JBSON_BSON_ARRAY        = 0x04,
    JBSON_BSON_BINARY       = 0x05,
    JBSON_BSON_UNDEFINED    = 0x06,  /* Deprecated */
    JBSON_BSON_OBJECTID     = 0x07,
    JBSON_BSON_BOOL         = 0x08,
    JBSON_BSON_DATETIME     = 0x09,
    JBSON_BSON_NULL         = 0x0A,
    JBSON_BSON_REGEX        = 0x0B,
    JBSON_BSON_DBPOINTER    = 0x0C,  /* Deprecated */
    JBSON_BSON_JAVASCRIPT   = 0x0D,
    JBSON_BSON_SYMBOL       = 0x0E,  /* Deprecated */
    JBSON_BSON_CODEWSCOPE   = 0x0F,
    JBSON_BSON_INT32        = 0x10,
    JBSON_BSON_TIMESTAMP    = 0x11,
    JBSON_BSON_INT64        = 0x12,
    JBSON_BSON_DECIMAL128   = 0x13,
    JBSON_BSON_MINKEY       = 0xFF,
    JBSON_BSON_MAXKEY       = 0x7F
} jbson_bson_type_t;

/** BSON binary subtypes */
typedef enum jbson_binary_subtype {
    JBSON_BINARY_GENERIC    = 0x00,
    JBSON_BINARY_FUNCTION   = 0x01,
    JBSON_BINARY_OLD        = 0x02,  /* Deprecated */
    JBSON_BINARY_UUID_OLD   = 0x03,  /* Deprecated */
    JBSON_BINARY_UUID       = 0x04,
    JBSON_BINARY_MD5        = 0x05,
    JBSON_BINARY_ENCRYPTED  = 0x06,
    JBSON_BINARY_COLUMN     = 0x07,
    JBSON_BINARY_USER       = 0x80   /* User-defined (0x80-0xFF) */
} jbson_binary_subtype_t;

/*============================================================================
 * SIZE LIMITS
 *===========================================================================*/

/** Maximum BSON document size (16 MB) */
#define JBSON_MAX_BSON_SIZE     (16 * 1024 * 1024)

/** Maximum nesting depth */
#define JBSON_MAX_DEPTH         128

/** Maximum string length (16 MB) */
#define JBSON_MAX_STRING_LEN    (16 * 1024 * 1024)

/** Minimum BSON document size (empty doc: size + null terminator) */
#define JBSON_MIN_BSON_SIZE     5

/*============================================================================
 * INTERNAL VALUE TYPES
 *===========================================================================*/

/** JSON value types for internal parsing */
typedef enum jbson_json_type {
    JBSON_JSON_NULL,
    JBSON_JSON_BOOL,
    JBSON_JSON_NUMBER_INT,
    JBSON_JSON_NUMBER_FLOAT,
    JBSON_JSON_STRING,
    JBSON_JSON_ARRAY,
    JBSON_JSON_OBJECT
} jbson_json_type_t;

#ifdef __cplusplus
}
#endif

#endif /* JBSON_TYPES_H */
