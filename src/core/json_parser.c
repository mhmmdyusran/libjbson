/**
 * @file json_parser.c
 * @brief JSON tokenizer and recursive descent parser implementation
 */

#include "json_parser.h"
#include "bson_builder.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <float.h>
#include <stdio.h>

/*============================================================================
 * CHARACTER CLASSIFICATION
 *===========================================================================*/

static inline bool is_whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static inline bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static inline bool is_hex_digit(char c) {
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static inline int hex_digit_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/*============================================================================
 * PARSER INITIALIZATION
 *===========================================================================*/

void json_parser_init(
    json_parser_t* parser,
    const char* input,
    size_t input_len,
    const jbson_json_options_t* options)
{
    memset(parser, 0, sizeof(*parser));
    
    parser->input = input;
    parser->input_len = input_len ? input_len : strlen(input);
    parser->pos = 0;
    parser->depth = 0;
    parser->token_type = JSON_TOKEN_EOF;
    parser->error = JBSON_OK;
    
    /* Apply options */
    if (options) {
        parser->max_depth = options->max_depth ? options->max_depth : JBSON_MAX_DEPTH;
        parser->max_string_len = options->max_string_len ? options->max_string_len : JBSON_MAX_STRING_LEN;
        parser->allow_comments = options->allow_comments;
        parser->allow_trailing_comma = options->allow_trailing_comma;
        parser->allow_nan_inf = options->allow_nan_inf;
    } else {
        parser->max_depth = JBSON_MAX_DEPTH;
        parser->max_string_len = JBSON_MAX_STRING_LEN;
        parser->allow_comments = false;
        parser->allow_trailing_comma = false;
        parser->allow_nan_inf = false;
    }
}

/*============================================================================
 * HELPER MACROS
 *===========================================================================*/

#define PEEK()       (parser->pos < parser->input_len ? parser->input[parser->pos] : '\0')
#define ADVANCE()    (parser->pos++)
#define AT_END()     (parser->pos >= parser->input_len)
#define REMAINING()  (parser->input_len - parser->pos)

#define SET_ERROR(err) do { \
    parser->error = (err); \
    parser->error_offset = parser->pos; \
    parser->token_type = JSON_TOKEN_ERROR; \
} while(0)

/*============================================================================
 * SKIP WHITESPACE AND COMMENTS
 *===========================================================================*/

static void skip_whitespace(json_parser_t* parser) {
    while (!AT_END()) {
        char c = PEEK();
        
        if (is_whitespace(c)) {
            ADVANCE();
            continue;
        }
        
        /* Handle comments if allowed */
        if (parser->allow_comments && c == '/') {
            if (parser->pos + 1 < parser->input_len) {
                char next = parser->input[parser->pos + 1];
                
                if (next == '/') {
                    /* Single-line comment */
                    parser->pos += 2;
                    while (!AT_END() && PEEK() != '\n') {
                        ADVANCE();
                    }
                    continue;
                } else if (next == '*') {
                    /* Multi-line comment */
                    parser->pos += 2;
                    while (parser->pos + 1 < parser->input_len) {
                        if (parser->input[parser->pos] == '*' && 
                            parser->input[parser->pos + 1] == '/') {
                            parser->pos += 2;
                            break;
                        }
                        ADVANCE();
                    }
                    continue;
                }
            }
        }
        
        break;
    }
}

/*============================================================================
 * TOKEN PARSING
 *===========================================================================*/

static bool parse_string_token(json_parser_t* parser) {
    ADVANCE(); /* Skip opening quote */
    parser->token_start = parser->pos;
    
    while (!AT_END()) {
        char c = PEEK();
        
        if (c == '"') {
            parser->token_len = parser->pos - parser->token_start;
            ADVANCE(); /* Skip closing quote */
            parser->token_type = JSON_TOKEN_STRING;
            return true;
        }
        
        if (c == '\\') {
            ADVANCE();
            if (AT_END()) {
                SET_ERROR(JBSON_ERR_JSON_UNTERMINATED);
                return false;
            }
            
            char escape = PEEK();
            if (escape == 'u') {
                /* Unicode escape \uXXXX */
                if (REMAINING() < 5) {
                    SET_ERROR(JBSON_ERR_JSON_ESCAPE);
                    return false;
                }
                for (int i = 1; i <= 4; i++) {
                    if (!is_hex_digit(parser->input[parser->pos + i])) {
                        SET_ERROR(JBSON_ERR_JSON_ESCAPE);
                        return false;
                    }
                }
                parser->pos += 5;
            } else if (escape == '"' || escape == '\\' || escape == '/' ||
                       escape == 'b' || escape == 'f' || escape == 'n' ||
                       escape == 'r' || escape == 't') {
                ADVANCE();
            } else {
                SET_ERROR(JBSON_ERR_JSON_ESCAPE);
                return false;
            }
        } else if ((unsigned char)c < 0x20) {
            /* Control characters not allowed in strings */
            SET_ERROR(JBSON_ERR_JSON_INVALID);
            return false;
        } else {
            ADVANCE();
        }
    }
    
    SET_ERROR(JBSON_ERR_JSON_UNTERMINATED);
    return false;
}

static bool parse_number_token(json_parser_t* parser) {
    parser->token_start = parser->pos;
    parser->num_is_float = false;
    
    /* Optional negative sign */
    if (PEEK() == '-') {
        ADVANCE();
    }
    
    /* Integer part */
    if (PEEK() == '0') {
        ADVANCE();
    } else if (is_digit(PEEK())) {
        while (!AT_END() && is_digit(PEEK())) {
            ADVANCE();
        }
    } else {
        SET_ERROR(JBSON_ERR_JSON_NUMBER);
        return false;
    }
    
    /* Fractional part */
    if (!AT_END() && PEEK() == '.') {
        parser->num_is_float = true;
        ADVANCE();
        if (AT_END() || !is_digit(PEEK())) {
            SET_ERROR(JBSON_ERR_JSON_NUMBER);
            return false;
        }
        while (!AT_END() && is_digit(PEEK())) {
            ADVANCE();
        }
    }
    
    /* Exponent part */
    if (!AT_END() && (PEEK() == 'e' || PEEK() == 'E')) {
        parser->num_is_float = true;
        ADVANCE();
        if (!AT_END() && (PEEK() == '+' || PEEK() == '-')) {
            ADVANCE();
        }
        if (AT_END() || !is_digit(PEEK())) {
            SET_ERROR(JBSON_ERR_JSON_NUMBER);
            return false;
        }
        while (!AT_END() && is_digit(PEEK())) {
            ADVANCE();
        }
    }
    
    parser->token_len = parser->pos - parser->token_start;
    
    /* Parse the number value */
    char* num_str = (char*)jbson_internal_malloc(parser->token_len + 1);
    if (!num_str) {
        SET_ERROR(JBSON_ERR_NOMEM);
        return false;
    }
    memcpy(num_str, parser->input + parser->token_start, parser->token_len);
    num_str[parser->token_len] = '\0';
    
    char* endptr;
    errno = 0;
    
    if (parser->num_is_float) {
        parser->num_float = strtod(num_str, &endptr);
        if (errno == ERANGE) {
            jbson_internal_free(num_str);
            SET_ERROR(JBSON_ERR_OVERFLOW);
            return false;
        }
    } else {
        /* Try to parse as int64 first */
        parser->num_int = strtoll(num_str, &endptr, 10);
        if (errno == ERANGE) {
            /* Try as double for very large numbers */
            errno = 0;
            parser->num_float = strtod(num_str, &endptr);
            parser->num_is_float = true;
            if (errno == ERANGE) {
                jbson_internal_free(num_str);
                SET_ERROR(JBSON_ERR_OVERFLOW);
                return false;
            }
        }
    }
    
    jbson_internal_free(num_str);
    parser->token_type = JSON_TOKEN_NUMBER;
    return true;
}

static bool parse_keyword(json_parser_t* parser, const char* keyword, 
                          size_t len, json_token_type_t type) {
    if (REMAINING() >= len && 
        memcmp(parser->input + parser->pos, keyword, len) == 0) {
        parser->token_start = parser->pos;
        parser->token_len = len;
        parser->pos += len;
        parser->token_type = type;
        return true;
    }
    return false;
}

bool json_parser_next_token(json_parser_t* parser) {
    skip_whitespace(parser);
    
    if (AT_END()) {
        parser->token_type = JSON_TOKEN_EOF;
        return true;
    }
    
    char c = PEEK();
    
    switch (c) {
        case '{':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_LBRACE;
            return true;
            
        case '}':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_RBRACE;
            return true;
            
        case '[':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_LBRACKET;
            return true;
            
        case ']':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_RBRACKET;
            return true;
            
        case ':':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_COLON;
            return true;
            
        case ',':
            parser->token_start = parser->pos;
            parser->token_len = 1;
            ADVANCE();
            parser->token_type = JSON_TOKEN_COMMA;
            return true;
            
        case '"':
            return parse_string_token(parser);
            
        case 't':
            if (parse_keyword(parser, "true", 4, JSON_TOKEN_TRUE)) {
                return true;
            }
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
            
        case 'f':
            if (parse_keyword(parser, "false", 5, JSON_TOKEN_FALSE)) {
                return true;
            }
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
            
        case 'n':
            if (parse_keyword(parser, "null", 4, JSON_TOKEN_NULL)) {
                return true;
            }
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
            
        case '-':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            return parse_number_token(parser);
            
        case 'N':
            if (parser->allow_nan_inf && parse_keyword(parser, "NaN", 3, JSON_TOKEN_NUMBER)) {
                parser->num_is_float = true;
                parser->num_float = NAN;
                return true;
            }
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
            
        case 'I':
            if (parser->allow_nan_inf && parse_keyword(parser, "Infinity", 8, JSON_TOKEN_NUMBER)) {
                parser->num_is_float = true;
                parser->num_float = INFINITY;
                return true;
            }
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
            
        default:
            SET_ERROR(JBSON_ERR_JSON_UNEXPECTED);
            return false;
    }
}

/*============================================================================
 * STRING EXTRACTION (WITH UNESCAPING)
 *===========================================================================*/

char* json_parser_get_string(json_parser_t* parser, size_t* out_len) {
    if (parser->token_type != JSON_TOKEN_STRING) {
        return NULL;
    }
    
    /* Allocate output buffer (worst case: same size as input) */
    size_t max_len = parser->token_len;
    char* result = (char*)jbson_internal_malloc(max_len + 1);
    if (!result) {
        parser->error = JBSON_ERR_NOMEM;
        return NULL;
    }
    
    const char* src = parser->input + parser->token_start;
    const char* end = src + parser->token_len;
    char* dst = result;
    
    while (src < end) {
        if (*src == '\\') {
            src++;
            switch (*src) {
                case '"':  *dst++ = '"';  break;
                case '\\': *dst++ = '\\'; break;
                case '/':  *dst++ = '/';  break;
                case 'b':  *dst++ = '\b'; break;
                case 'f':  *dst++ = '\f'; break;
                case 'n':  *dst++ = '\n'; break;
                case 'r':  *dst++ = '\r'; break;
                case 't':  *dst++ = '\t'; break;
                case 'u': {
                    /* Parse \uXXXX */
                    src++;
                    uint32_t codepoint = 0;
                    for (int i = 0; i < 4; i++) {
                        codepoint = (codepoint << 4) | hex_digit_value(*src++);
                    }
                    src--; /* Will be incremented at end of loop */
                    
                    /* Handle surrogate pairs */
                    if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
                        if (src + 5 < end && src[1] == '\\' && src[2] == 'u') {
                            src += 3;
                            uint32_t low = 0;
                            for (int i = 0; i < 4; i++) {
                                low = (low << 4) | hex_digit_value(*src++);
                            }
                            src--;
                            if (low >= 0xDC00 && low <= 0xDFFF) {
                                codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                            }
                        }
                    }
                    
                    /* Encode as UTF-8 */
                    if (codepoint < 0x80) {
                        *dst++ = (char)codepoint;
                    } else if (codepoint < 0x800) {
                        *dst++ = (char)(0xC0 | (codepoint >> 6));
                        *dst++ = (char)(0x80 | (codepoint & 0x3F));
                    } else if (codepoint < 0x10000) {
                        *dst++ = (char)(0xE0 | (codepoint >> 12));
                        *dst++ = (char)(0x80 | ((codepoint >> 6) & 0x3F));
                        *dst++ = (char)(0x80 | (codepoint & 0x3F));
                    } else {
                        *dst++ = (char)(0xF0 | (codepoint >> 18));
                        *dst++ = (char)(0x80 | ((codepoint >> 12) & 0x3F));
                        *dst++ = (char)(0x80 | ((codepoint >> 6) & 0x3F));
                        *dst++ = (char)(0x80 | (codepoint & 0x3F));
                    }
                    break;
                }
                default:
                    *dst++ = *src;
                    break;
            }
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    
    *dst = '\0';
    if (out_len) {
        *out_len = (size_t)(dst - result);
    }
    
    return result;
}

/*============================================================================
 * RECURSIVE DESCENT PARSER -> BSON BUILDER
 *===========================================================================*/

/* Forward declarations */
static jbson_error_t parse_value(json_parser_t* parser, jbson_buffer_t* buf, const char* key);
static jbson_error_t parse_object(json_parser_t* parser, jbson_buffer_t* buf, bool is_top_level);
static jbson_error_t parse_array(json_parser_t* parser, jbson_buffer_t* buf, const char* key);

static jbson_error_t parse_object(json_parser_t* parser, jbson_buffer_t* buf, bool is_top_level) {
    (void)is_top_level;  /* Reserved for future use */
    
    /* Expect { */
    if (parser->token_type != JSON_TOKEN_LBRACE) {
        return JBSON_ERR_JSON_UNEXPECTED;
    }
    
    /* Track nesting depth */
    if (++parser->depth > parser->max_depth) {
        parser->error_offset = parser->pos;
        return JBSON_ERR_JSON_DEPTH;
    }
    
    /* Reserve space for document size (will be filled in later) */
    size_t size_offset = buf->size;
    jbson_error_t err = jbson_buffer_append(buf, "\0\0\0\0", 4);
    if (err != JBSON_OK) return err;
    
    /* Parse members */
    if (!json_parser_next_token(parser)) {
        return parser->error;
    }
    
    bool first = true;
    while (parser->token_type != JSON_TOKEN_RBRACE) {
        if (!first) {
            /* Expect comma */
            if (parser->token_type != JSON_TOKEN_COMMA) {
                parser->error_offset = parser->pos;
                return JBSON_ERR_JSON_UNEXPECTED;
            }
            if (!json_parser_next_token(parser)) {
                return parser->error;
            }
            
            /* Check for trailing comma */
            if (parser->token_type == JSON_TOKEN_RBRACE) {
                if (parser->allow_trailing_comma) {
                    break;
                }
                parser->error_offset = parser->pos;
                return JBSON_ERR_JSON_UNEXPECTED;
            }
        }
        first = false;
        
        /* Expect string key */
        if (parser->token_type != JSON_TOKEN_STRING) {
            parser->error_offset = parser->pos;
            return JBSON_ERR_JSON_KEY;
        }
        
        size_t key_len;
        char* key = json_parser_get_string(parser, &key_len);
        if (!key) return JBSON_ERR_NOMEM;
        
        /* Expect colon */
        if (!json_parser_next_token(parser)) {
            jbson_internal_free(key);
            return parser->error;
        }
        if (parser->token_type != JSON_TOKEN_COLON) {
            jbson_internal_free(key);
            parser->error_offset = parser->pos;
            return JBSON_ERR_JSON_UNEXPECTED;
        }
        
        /* Parse value */
        if (!json_parser_next_token(parser)) {
            jbson_internal_free(key);
            return parser->error;
        }
        
        err = parse_value(parser, buf, key);
        jbson_internal_free(key);
        if (err != JBSON_OK) return err;
        
        /* Get next token */
        if (!json_parser_next_token(parser)) {
            return parser->error;
        }
    }
    
    /* Write null terminator */
    err = jbson_buffer_append_byte(buf, 0x00);
    if (err != JBSON_OK) return err;
    
    /* Fill in document size */
    int32_t doc_size = (int32_t)(buf->size - size_offset);
    jbson_write_le32(buf->data + size_offset, doc_size);
    
    parser->depth--;
    return JBSON_OK;
}

static jbson_error_t parse_array(json_parser_t* parser, jbson_buffer_t* buf, const char* key) {
    /* Write array type + key */
    jbson_error_t err = jbson_buffer_append_byte(buf, JBSON_BSON_ARRAY);
    if (err != JBSON_OK) return err;
    err = jbson_buffer_append_cstring(buf, key);
    if (err != JBSON_OK) return err;
    
    /* Track nesting depth */
    if (++parser->depth > parser->max_depth) {
        parser->error_offset = parser->pos;
        return JBSON_ERR_JSON_DEPTH;
    }
    
    /* Reserve space for array document size */
    size_t size_offset = buf->size;
    err = jbson_buffer_append(buf, "\0\0\0\0", 4);
    if (err != JBSON_OK) return err;
    
    /* Parse elements */
    if (!json_parser_next_token(parser)) {
        return parser->error;
    }
    
    char index_str[16];
    int index = 0;
    bool first = true;
    
    while (parser->token_type != JSON_TOKEN_RBRACKET) {
        if (!first) {
            /* Expect comma */
            if (parser->token_type != JSON_TOKEN_COMMA) {
                parser->error_offset = parser->pos;
                return JBSON_ERR_JSON_UNEXPECTED;
            }
            if (!json_parser_next_token(parser)) {
                return parser->error;
            }
            
            /* Check for trailing comma */
            if (parser->token_type == JSON_TOKEN_RBRACKET) {
                if (parser->allow_trailing_comma) {
                    break;
                }
                parser->error_offset = parser->pos;
                return JBSON_ERR_JSON_UNEXPECTED;
            }
        }
        first = false;
        
        /* Array index as string key */
        snprintf(index_str, sizeof(index_str), "%d", index++);
        
        err = parse_value(parser, buf, index_str);
        if (err != JBSON_OK) return err;
        
        /* Get next token */
        if (!json_parser_next_token(parser)) {
            return parser->error;
        }
    }
    
    /* Write null terminator */
    err = jbson_buffer_append_byte(buf, 0x00);
    if (err != JBSON_OK) return err;
    
    /* Fill in array document size */
    int32_t doc_size = (int32_t)(buf->size - size_offset);
    jbson_write_le32(buf->data + size_offset, doc_size);
    
    parser->depth--;
    return JBSON_OK;
}

static jbson_error_t parse_value(json_parser_t* parser, jbson_buffer_t* buf, const char* key) {
    jbson_error_t err;
    
    switch (parser->token_type) {
        case JSON_TOKEN_NULL:
            err = jbson_buffer_append_byte(buf, JBSON_BSON_NULL);
            if (err != JBSON_OK) return err;
            return jbson_buffer_append_cstring(buf, key);
            
        case JSON_TOKEN_TRUE:
            err = jbson_buffer_append_byte(buf, JBSON_BSON_BOOL);
            if (err != JBSON_OK) return err;
            err = jbson_buffer_append_cstring(buf, key);
            if (err != JBSON_OK) return err;
            return jbson_buffer_append_byte(buf, 0x01);
            
        case JSON_TOKEN_FALSE:
            err = jbson_buffer_append_byte(buf, JBSON_BSON_BOOL);
            if (err != JBSON_OK) return err;
            err = jbson_buffer_append_cstring(buf, key);
            if (err != JBSON_OK) return err;
            return jbson_buffer_append_byte(buf, 0x00);
            
        case JSON_TOKEN_NUMBER: {
            if (parser->num_is_float) {
                /* Double */
                err = jbson_buffer_append_byte(buf, JBSON_BSON_DOUBLE);
                if (err != JBSON_OK) return err;
                err = jbson_buffer_append_cstring(buf, key);
                if (err != JBSON_OK) return err;
                uint8_t double_buf[8];
                jbson_write_double_le(double_buf, parser->num_float);
                return jbson_buffer_append(buf, double_buf, 8);
            } else {
                /* Integer: use int32 if fits, otherwise int64 */
                if (parser->num_int >= INT32_MIN && parser->num_int <= INT32_MAX) {
                    err = jbson_buffer_append_byte(buf, JBSON_BSON_INT32);
                    if (err != JBSON_OK) return err;
                    err = jbson_buffer_append_cstring(buf, key);
                    if (err != JBSON_OK) return err;
                    uint8_t int_buf[4];
                    jbson_write_le32(int_buf, (int32_t)parser->num_int);
                    return jbson_buffer_append(buf, int_buf, 4);
                } else {
                    err = jbson_buffer_append_byte(buf, JBSON_BSON_INT64);
                    if (err != JBSON_OK) return err;
                    err = jbson_buffer_append_cstring(buf, key);
                    if (err != JBSON_OK) return err;
                    uint8_t int_buf[8];
                    jbson_write_le64(int_buf, parser->num_int);
                    return jbson_buffer_append(buf, int_buf, 8);
                }
            }
        }
        
        case JSON_TOKEN_STRING: {
            size_t str_len;
            char* str = json_parser_get_string(parser, &str_len);
            if (!str) return JBSON_ERR_NOMEM;
            
            err = jbson_buffer_append_byte(buf, JBSON_BSON_STRING);
            if (err != JBSON_OK) { jbson_internal_free(str); return err; }
            err = jbson_buffer_append_cstring(buf, key);
            if (err != JBSON_OK) { jbson_internal_free(str); return err; }
            
            /* Write string length (including null terminator) */
            uint8_t len_buf[4];
            jbson_write_le32(len_buf, (int32_t)(str_len + 1));
            err = jbson_buffer_append(buf, len_buf, 4);
            if (err != JBSON_OK) { jbson_internal_free(str); return err; }
            
            /* Write string content + null */
            err = jbson_buffer_append(buf, str, str_len);
            if (err != JBSON_OK) { jbson_internal_free(str); return err; }
            err = jbson_buffer_append_byte(buf, 0x00);
            jbson_internal_free(str);
            return err;
        }
        
        case JSON_TOKEN_LBRACKET:
            return parse_array(parser, buf, key);
            
        case JSON_TOKEN_LBRACE: {
            /* Nested object */
            err = jbson_buffer_append_byte(buf, JBSON_BSON_DOCUMENT);
            if (err != JBSON_OK) return err;
            err = jbson_buffer_append_cstring(buf, key);
            if (err != JBSON_OK) return err;
            return parse_object(parser, buf, false);
        }
        
        default:
            parser->error_offset = parser->pos;
            return JBSON_ERR_JSON_UNEXPECTED;
    }
}

jbson_error_t json_parse_to_bson(json_parser_t* parser, jbson_buffer_t* output) {
    /* Get first token */
    if (!json_parser_next_token(parser)) {
        return parser->error;
    }
    
    /* JSON must be an object for BSON conversion */
    if (parser->token_type == JSON_TOKEN_EOF) {
        return JBSON_ERR_JSON_EMPTY;
    }
    
    if (parser->token_type != JSON_TOKEN_LBRACE) {
        parser->error_offset = parser->pos;
        return JBSON_ERR_JSON_UNEXPECTED;
    }
    
    jbson_error_t err = parse_object(parser, output, true);
    if (err != JBSON_OK) {
        return err;
    }
    
    /* Check for trailing content */
    if (!json_parser_next_token(parser)) {
        return parser->error;
    }
    
    if (parser->token_type != JSON_TOKEN_EOF) {
        parser->error_offset = parser->pos;
        return JBSON_ERR_JSON_TRAILING;
    }
    
    return JBSON_OK;
}
