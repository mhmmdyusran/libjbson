/**
 * @file jbson_mem.c
 * @brief Memory management implementation for libjbson
 */

#include "jbson_internal.h"
#include <stdlib.h>
#include <string.h>

/*============================================================================
 * CUSTOM ALLOCATOR STATE
 *===========================================================================*/

static jbson_malloc_fn  g_malloc_fn  = NULL;
static jbson_realloc_fn g_realloc_fn = NULL;
static jbson_free_fn    g_free_fn    = NULL;
static void*            g_alloc_ctx  = NULL;

/*============================================================================
 * PUBLIC MEMORY FUNCTIONS
 *===========================================================================*/

void jbson_set_allocator(
    jbson_malloc_fn  malloc_fn,
    jbson_realloc_fn realloc_fn,
    jbson_free_fn    free_fn,
    void*            ctx)
{
    g_malloc_fn  = malloc_fn;
    g_realloc_fn = realloc_fn;
    g_free_fn    = free_fn;
    g_alloc_ctx  = ctx;
}

void jbson_free(void* ptr) {
    if (!ptr) return;
    
    if (g_free_fn) {
        g_free_fn(ptr, g_alloc_ctx);
    } else {
        free(ptr);
    }
}

/*============================================================================
 * INTERNAL MEMORY FUNCTIONS
 *===========================================================================*/

void* jbson_internal_malloc(size_t size) {
    if (size == 0) return NULL;
    
    if (g_malloc_fn) {
        return g_malloc_fn(size, g_alloc_ctx);
    }
    return malloc(size);
}

void* jbson_internal_realloc(void* ptr, size_t size) {
    if (size == 0) {
        jbson_internal_free(ptr);
        return NULL;
    }
    
    if (g_realloc_fn) {
        return g_realloc_fn(ptr, size, g_alloc_ctx);
    }
    return realloc(ptr, size);
}

void jbson_internal_free(void* ptr) {
    jbson_free(ptr);
}

/*============================================================================
 * DYNAMIC BUFFER IMPLEMENTATION
 *===========================================================================*/

/** Initial buffer capacity */
#define JBSON_BUFFER_INITIAL_CAPACITY 256

/** Growth factor (multiply by 2) */
#define JBSON_BUFFER_GROWTH_FACTOR 2

jbson_error_t jbson_buffer_reserve(jbson_buffer_t* buf, size_t needed) {
    if (needed <= buf->capacity) {
        return JBSON_OK;
    }
    
    /* Calculate new capacity */
    size_t new_capacity = buf->capacity;
    if (new_capacity == 0) {
        new_capacity = JBSON_BUFFER_INITIAL_CAPACITY;
    }
    
    while (new_capacity < needed) {
        /* Check for overflow */
        if (new_capacity > SIZE_MAX / JBSON_BUFFER_GROWTH_FACTOR) {
            return JBSON_ERR_NOMEM;
        }
        new_capacity *= JBSON_BUFFER_GROWTH_FACTOR;
    }
    
    /* Reallocate */
    uint8_t* new_data = (uint8_t*)jbson_internal_realloc(buf->data, new_capacity);
    if (!new_data) {
        return JBSON_ERR_NOMEM;
    }
    
    buf->data = new_data;
    buf->capacity = new_capacity;
    return JBSON_OK;
}

jbson_error_t jbson_buffer_append(jbson_buffer_t* buf, const void* data, size_t len) {
    if (len == 0) return JBSON_OK;
    
    size_t needed = buf->size + len;
    if (needed < buf->size) { /* Overflow check */
        return JBSON_ERR_NOMEM;
    }
    
    jbson_error_t err = jbson_buffer_reserve(buf, needed);
    if (err != JBSON_OK) {
        return err;
    }
    
    memcpy(buf->data + buf->size, data, len);
    buf->size = needed;
    return JBSON_OK;
}

jbson_error_t jbson_buffer_append_byte(jbson_buffer_t* buf, uint8_t byte) {
    return jbson_buffer_append(buf, &byte, 1);
}

jbson_error_t jbson_buffer_append_cstring(jbson_buffer_t* buf, const char* str) {
    size_t len = strlen(str) + 1; /* Include null terminator */
    return jbson_buffer_append(buf, str, len);
}
