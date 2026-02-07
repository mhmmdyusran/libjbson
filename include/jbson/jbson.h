#ifndef JBSON_H
#define JBSON_H

/**
 * @file jbson.h
 * @brief libjbson - Bidirectional JSON <-> BSON conversion library
 * 
 * A professional C11 library for converting between JSON and BSON formats.
 * 
 * Features:
 *   - Pure C11 implementation, no external dependencies
 *   - Error codes (no exceptions)
 *   - Heap-allocated results (caller must free)
 *   - Custom allocator support
 *   - Thread-safe by design
 * 
 * Basic usage:
 * @code
 *   jbson_result_t r = jbson_json_to_bson("{\"key\":\"value\"}", 0, NULL);
 *   if (r.error == JBSON_OK) {
 *       // use r.data, r.size
 *       jbson_free(r.data);
 *   }
 * @endcode
 */

#include "jbson_types.h"
#include "jbson_error.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * VERSION
 *===========================================================================*/

#define JBSON_VERSION_MAJOR  1
#define JBSON_VERSION_MINOR  0
#define JBSON_VERSION_PATCH  0
#define JBSON_VERSION_STRING "1.0.0"

/*============================================================================
 * EXPORT MACROS
 *===========================================================================*/

#if defined(_WIN32) || defined(__CYGWIN__)
    #ifdef JBSON_BUILDING_DLL
        #define JBSON_API __declspec(dllexport)
    #elif defined(JBSON_USING_DLL)
        #define JBSON_API __declspec(dllimport)
    #else
        #define JBSON_API
    #endif
#else
    #if __GNUC__ >= 4
        #define JBSON_API __attribute__((visibility("default")))
    #else
        #define JBSON_API
    #endif
#endif

/*============================================================================
 * RESULT STRUCTURE
 *===========================================================================*/

/**
 * Result structure for conversion operations.
 * 
 * On success:
 *   - error = JBSON_OK
 *   - data  = heap-allocated buffer (caller MUST call jbson_free())
 *   - size  = size of data in bytes
 * 
 * On failure:
 *   - error = error code
 *   - data  = NULL
 *   - size  = 0
 *   - error_offset = byte offset where error occurred (if applicable)
 */
typedef struct jbson_result {
    uint8_t*      data;         /**< Output buffer (heap allocated) */
    size_t        size;         /**< Size of output data in bytes */
    jbson_error_t error;        /**< Error code (JBSON_OK on success) */
    size_t        error_offset; /**< Byte offset where error occurred */
} jbson_result_t;

/*============================================================================
 * CONVERSION OPTIONS
 *===========================================================================*/

/**
 * Options for JSON to BSON conversion.
 * Use jbson_json_options_default() to get default values.
 */
typedef struct jbson_json_options {
    size_t max_depth;           /**< Max nesting depth (0 = default: 128) */
    size_t max_string_len;      /**< Max string length (0 = default: 16MB) */
    bool   allow_comments;      /**< Allow single and multi-line comments */
    bool   allow_trailing_comma;/**< Allow trailing comma in arrays/objects */
    bool   allow_nan_inf;       /**< Allow NaN, Infinity, -Infinity */
} jbson_json_options_t;

/**
 * Options for BSON to JSON conversion.
 * Use jbson_bson_options_default() to get default values.
 */
typedef struct jbson_bson_options {
    bool   relaxed_mode;        /**< Use MongoDB Extended JSON v2 relaxed */
    bool   pretty_print;        /**< Add indentation and newlines */
    size_t indent_size;         /**< Spaces per indent level (default: 2) */
    bool   escape_unicode;      /**< Escape non-ASCII as \uXXXX */
} jbson_bson_options_t;

/*============================================================================
 * CORE CONVERSION FUNCTIONS
 *===========================================================================*/

/**
 * Convert JSON string to BSON document.
 *
 * @param json       Input JSON string (UTF-8, null-terminated or sized)
 * @param json_len   Length of JSON string in bytes (0 = use strlen)
 * @param options    Conversion options (NULL = use defaults)
 * @return           Result structure with BSON data or error
 *
 * @note Caller MUST call jbson_free(result.data) after use.
 * @note Input must be a valid JSON object (starting with '{')
 *
 * Example:
 * @code
 *   jbson_result_t r = jbson_json_to_bson("{\"name\":\"test\"}", 0, NULL);
 *   if (r.error == JBSON_OK) {
 *       // r.data contains BSON, r.size is the length
 *       jbson_free(r.data);
 *   } else {
 *       fprintf(stderr, "Error at offset %zu: %s\n",
 *               r.error_offset, jbson_error_string(r.error));
 *   }
 * @endcode
 */
JBSON_API jbson_result_t jbson_json_to_bson(
    const char*                 json,
    size_t                      json_len,
    const jbson_json_options_t* options
);

/**
 * Convert BSON document to JSON string.
 *
 * @param bson       Input BSON data
 * @param bson_len   Length of BSON data in bytes
 * @param options    Conversion options (NULL = use defaults)
 * @return           Result structure with JSON string or error
 *
 * @note Result data is a null-terminated UTF-8 string.
 * @note result.size includes the null terminator.
 * @note Caller MUST call jbson_free(result.data) after use.
 *
 * Example:
 * @code
 *   jbson_result_t r = jbson_bson_to_json(bson_data, bson_len, NULL);
 *   if (r.error == JBSON_OK) {
 *       printf("%s\n", (char*)r.data);
 *       jbson_free(r.data);
 *   }
 * @endcode
 */
JBSON_API jbson_result_t jbson_bson_to_json(
    const uint8_t*              bson,
    size_t                      bson_len,
    const jbson_bson_options_t* options
);

/*============================================================================
 * MEMORY MANAGEMENT
 *===========================================================================*/

/**
 * Free memory allocated by jbson functions.
 * 
 * @param ptr  Pointer to free (safe to pass NULL)
 */
JBSON_API void jbson_free(void* ptr);

/**
 * Custom allocator function types.
 */
typedef void* (*jbson_malloc_fn)(size_t size, void* ctx);
typedef void* (*jbson_realloc_fn)(void* ptr, size_t size, void* ctx);
typedef void  (*jbson_free_fn)(void* ptr, void* ctx);

/**
 * Set custom memory allocator.
 * 
 * @param malloc_fn   Custom malloc function (NULL = use default)
 * @param realloc_fn  Custom realloc function (NULL = use default)
 * @param free_fn     Custom free function (NULL = use default)
 * @param ctx         User context passed to allocator functions
 * 
 * @note This affects all subsequent allocations.
 * @note Pass all NULL to reset to default allocator.
 */
JBSON_API void jbson_set_allocator(
    jbson_malloc_fn  malloc_fn,
    jbson_realloc_fn realloc_fn,
    jbson_free_fn    free_fn,
    void*            ctx
);

/*============================================================================
 * VALIDATION FUNCTIONS
 *===========================================================================*/

/**
 * Validate JSON without converting.
 * 
 * @param json          Input JSON string
 * @param json_len      Length (0 = use strlen)
 * @param error_offset  Output: byte offset of error (may be NULL)
 * @return              JBSON_OK if valid, error code otherwise
 */
JBSON_API jbson_error_t jbson_validate_json(
    const char* json,
    size_t      json_len,
    size_t*     error_offset
);

/**
 * Validate BSON without converting.
 * 
 * @param bson          Input BSON data
 * @param bson_len      Length in bytes
 * @param error_offset  Output: byte offset of error (may be NULL)
 * @return              JBSON_OK if valid, error code otherwise
 */
JBSON_API jbson_error_t jbson_validate_bson(
    const uint8_t* bson,
    size_t         bson_len,
    size_t*        error_offset
);

/*============================================================================
 * UTILITY FUNCTIONS
 *===========================================================================*/

/**
 * Get default JSON options.
 */
JBSON_API jbson_json_options_t jbson_json_options_default(void);

/**
 * Get default BSON options.
 */
JBSON_API jbson_bson_options_t jbson_bson_options_default(void);

/**
 * Get library version string.
 */
JBSON_API const char* jbson_version(void);

/**
 * Get library version numbers.
 */
JBSON_API void jbson_version_numbers(int* major, int* minor, int* patch);

#ifdef __cplusplus
}
#endif

#endif /* JBSON_H */
