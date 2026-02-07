#ifndef JBSON_INTERNAL_H
#define JBSON_INTERNAL_H

/**
 * @file jbson_internal.h
 * @brief Internal utilities shared across libjbson modules
 */

#include "jbson/jbson.h"
#include <string.h>

/*============================================================================
 * INTERNAL MACROS
 *===========================================================================*/

/** Unused parameter marker */
#define JBSON_UNUSED(x) ((void)(x))

/** Array size helper */
#define JBSON_ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/** Min/Max helpers */
#define JBSON_MIN(a, b) ((a) < (b) ? (a) : (b))
#define JBSON_MAX(a, b) ((a) > (b) ? (a) : (b))

/** Likely/Unlikely branch hints */
#if defined(__GNUC__) || defined(__clang__)
    #define JBSON_LIKELY(x)   __builtin_expect(!!(x), 1)
    #define JBSON_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define JBSON_LIKELY(x)   (x)
    #define JBSON_UNLIKELY(x) (x)
#endif

/*============================================================================
 * BYTE ORDER UTILITIES
 *===========================================================================*/

/** Check if system is little-endian (BSON uses little-endian) */
static inline bool jbson_is_little_endian(void) {
    uint16_t test = 1;
    return *((uint8_t*)&test) == 1;
}

/** Write 32-bit integer in little-endian */
static inline void jbson_write_le32(uint8_t* buf, int32_t value) {
    buf[0] = (uint8_t)(value & 0xFF);
    buf[1] = (uint8_t)((value >> 8) & 0xFF);
    buf[2] = (uint8_t)((value >> 16) & 0xFF);
    buf[3] = (uint8_t)((value >> 24) & 0xFF);
}

/** Write 64-bit integer in little-endian */
static inline void jbson_write_le64(uint8_t* buf, int64_t value) {
    buf[0] = (uint8_t)(value & 0xFF);
    buf[1] = (uint8_t)((value >> 8) & 0xFF);
    buf[2] = (uint8_t)((value >> 16) & 0xFF);
    buf[3] = (uint8_t)((value >> 24) & 0xFF);
    buf[4] = (uint8_t)((value >> 32) & 0xFF);
    buf[5] = (uint8_t)((value >> 40) & 0xFF);
    buf[6] = (uint8_t)((value >> 48) & 0xFF);
    buf[7] = (uint8_t)((value >> 56) & 0xFF);
}

/** Read 32-bit integer from little-endian */
static inline int32_t jbson_read_le32(const uint8_t* buf) {
    return (int32_t)(
        ((uint32_t)buf[0]) |
        ((uint32_t)buf[1] << 8) |
        ((uint32_t)buf[2] << 16) |
        ((uint32_t)buf[3] << 24)
    );
}

/** Read 64-bit integer from little-endian */
static inline int64_t jbson_read_le64(const uint8_t* buf) {
    return (int64_t)(
        ((uint64_t)buf[0]) |
        ((uint64_t)buf[1] << 8) |
        ((uint64_t)buf[2] << 16) |
        ((uint64_t)buf[3] << 24) |
        ((uint64_t)buf[4] << 32) |
        ((uint64_t)buf[5] << 40) |
        ((uint64_t)buf[6] << 48) |
        ((uint64_t)buf[7] << 56)
    );
}

/** Write double in little-endian (IEEE 754) */
static inline void jbson_write_double_le(uint8_t* buf, double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    jbson_write_le64(buf, (int64_t)bits);
}

/** Read double from little-endian (IEEE 754) */
static inline double jbson_read_double_le(const uint8_t* buf) {
    uint64_t bits = (uint64_t)jbson_read_le64(buf);
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

/*============================================================================
 * MEMORY FUNCTIONS (DECLARATIONS)
 *===========================================================================*/

/* Internal memory allocation functions */
void* jbson_internal_malloc(size_t size);
void* jbson_internal_realloc(void* ptr, size_t size);
void  jbson_internal_free(void* ptr);

/*============================================================================
 * DYNAMIC BUFFER
 *===========================================================================*/

/**
 * Dynamic buffer for building BSON/JSON output.
 */
typedef struct jbson_buffer {
    uint8_t* data;      /**< Buffer data */
    size_t   size;      /**< Current used size */
    size_t   capacity;  /**< Allocated capacity */
} jbson_buffer_t;

/** Initialize buffer */
static inline void jbson_buffer_init(jbson_buffer_t* buf) {
    buf->data = NULL;
    buf->size = 0;
    buf->capacity = 0;
}

/** Free buffer */
static inline void jbson_buffer_free(jbson_buffer_t* buf) {
    if (buf->data) {
        jbson_internal_free(buf->data);
        buf->data = NULL;
    }
    buf->size = 0;
    buf->capacity = 0;
}

/** Ensure buffer has at least 'needed' bytes of capacity */
jbson_error_t jbson_buffer_reserve(jbson_buffer_t* buf, size_t needed);

/** Append data to buffer */
jbson_error_t jbson_buffer_append(jbson_buffer_t* buf, const void* data, size_t len);

/** Append single byte to buffer */
jbson_error_t jbson_buffer_append_byte(jbson_buffer_t* buf, uint8_t byte);

/** Append null-terminated string (including null) */
jbson_error_t jbson_buffer_append_cstring(jbson_buffer_t* buf, const char* str);

/** Release buffer ownership (returns data pointer, caller must free) */
static inline uint8_t* jbson_buffer_release(jbson_buffer_t* buf, size_t* out_size) {
    uint8_t* data = buf->data;
    *out_size = buf->size;
    buf->data = NULL;
    buf->size = 0;
    buf->capacity = 0;
    return data;
}

#endif /* JBSON_INTERNAL_H */
