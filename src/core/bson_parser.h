#ifndef BSON_PARSER_H
#define BSON_PARSER_H

/**
 * @file bson_parser.h
 * @brief Internal BSON parser interface
 */

#include "jbson_internal.h"

/*============================================================================
 * BSON PARSER STATE
 *===========================================================================*/

typedef struct bson_parser {
    const uint8_t*  data;           /**< Input BSON data */
    size_t          data_len;       /**< Input length */
    size_t          pos;            /**< Current position */
    size_t          depth;          /**< Current nesting depth */
    
    /* Error state */
    jbson_error_t   error;
    size_t          error_offset;
} bson_parser_t;

/*============================================================================
 * BSON PARSER FUNCTIONS
 *===========================================================================*/

/**
 * Initialize BSON parser.
 */
void bson_parser_init(
    bson_parser_t* parser,
    const uint8_t* data,
    size_t data_len
);

/**
 * Parse BSON and convert to JSON string.
 * Output is null-terminated.
 */
jbson_error_t bson_parse_to_json(
    bson_parser_t* parser,
    jbson_buffer_t* output,
    const jbson_bson_options_t* options
);

/**
 * Validate BSON structure.
 */
jbson_error_t bson_parser_validate(
    bson_parser_t* parser
);

#endif /* BSON_PARSER_H */
