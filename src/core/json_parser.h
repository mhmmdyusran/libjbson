#ifndef JSON_PARSER_H
#define JSON_PARSER_H

/**
 * @file json_parser.h
 * @brief Internal JSON parser interface
 */

#include "jbson_internal.h"

/*============================================================================
 * JSON TOKEN TYPES
 *===========================================================================*/

typedef enum json_token_type {
    JSON_TOKEN_EOF,
    JSON_TOKEN_NULL,
    JSON_TOKEN_TRUE,
    JSON_TOKEN_FALSE,
    JSON_TOKEN_NUMBER,
    JSON_TOKEN_STRING,
    JSON_TOKEN_LBRACE,      /* { */
    JSON_TOKEN_RBRACE,      /* } */
    JSON_TOKEN_LBRACKET,    /* [ */
    JSON_TOKEN_RBRACKET,    /* ] */
    JSON_TOKEN_COLON,       /* : */
    JSON_TOKEN_COMMA,       /* , */
    JSON_TOKEN_ERROR
} json_token_type_t;

/*============================================================================
 * JSON PARSER STATE
 *===========================================================================*/

typedef struct json_parser {
    const char*     input;          /**< Input JSON string */
    size_t          input_len;      /**< Input length */
    size_t          pos;            /**< Current position */
    size_t          depth;          /**< Current nesting depth */
    
    /* Current token */
    json_token_type_t token_type;
    size_t            token_start;
    size_t            token_len;
    
    /* Parsed number value (when token_type == JSON_TOKEN_NUMBER) */
    bool              num_is_float;
    int64_t           num_int;
    double            num_float;
    
    /* Options */
    size_t          max_depth;
    size_t          max_string_len;
    bool            allow_comments;
    bool            allow_trailing_comma;
    bool            allow_nan_inf;
    
    /* Error state */
    jbson_error_t   error;
    size_t          error_offset;
} json_parser_t;

/*============================================================================
 * JSON PARSER FUNCTIONS
 *===========================================================================*/

/**
 * Initialize parser with input.
 */
void json_parser_init(
    json_parser_t* parser,
    const char* input,
    size_t input_len,
    const jbson_json_options_t* options
);

/**
 * Advance to next token.
 * Returns false on error (check parser->error).
 */
bool json_parser_next_token(json_parser_t* parser);

/**
 * Get string token content (unescaped).
 * Allocates memory, caller must free via jbson_internal_free().
 * Returns NULL on error.
 */
char* json_parser_get_string(json_parser_t* parser, size_t* out_len);

/**
 * Parse JSON and write to BSON buffer.
 * The buffer will contain a complete BSON document.
 */
jbson_error_t json_parse_to_bson(
    json_parser_t* parser,
    jbson_buffer_t* output
);

#endif /* JSON_PARSER_H */
