/**
 * @file bson_parser.c
 * @brief BSON decoder and JSON generator implementation
 */

#include "bson_parser.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <inttypes.h>

/*============================================================================
 * PARSER INITIALIZATION
 *===========================================================================*/

void bson_parser_init(
    bson_parser_t* parser,
    const uint8_t* data,
    size_t data_len)
{
    memset(parser, 0, sizeof(*parser));
    parser->data = data;
    parser->data_len = data_len;
    parser->pos = 0;
    parser->depth = 0;
    parser->error = JBSON_OK;
}

/*============================================================================
 * HELPER MACROS
 *===========================================================================*/

#define REMAINING() (parser->data_len - parser->pos)
#define AT(offset)  (parser->data[parser->pos + (offset)])
#define CURRENT()   (parser->data[parser->pos])

#define SET_ERROR(err) do { \
    parser->error = (err); \
    parser->error_offset = parser->pos; \
    return err; \
} while(0)

#define CHECK_REMAINING(n) do { \
    if (REMAINING() < (n)) SET_ERROR(JBSON_ERR_BSON_TRUNCATED); \
} while(0)

/*============================================================================
 * JSON OUTPUT HELPERS
 *===========================================================================*/

typedef struct json_output {
    jbson_buffer_t* buf;
    bool            pretty;
    size_t          indent_size;
    size_t          depth;
    bool            escape_unicode;
} json_output_t;

static jbson_error_t json_write(json_output_t* out, const char* str, size_t len) {
    return jbson_buffer_append(out->buf, str, len);
}

static jbson_error_t json_write_str(json_output_t* out, const char* str) {
    return jbson_buffer_append(out->buf, str, strlen(str));
}

static jbson_error_t json_write_char(json_output_t* out, char c) {
    return jbson_buffer_append_byte(out->buf, (uint8_t)c);
}

static jbson_error_t json_write_newline(json_output_t* out) {
    if (!out->pretty) return JBSON_OK;
    
    jbson_error_t err = json_write_char(out, '\n');
    if (err != JBSON_OK) return err;
    
    for (size_t i = 0; i < out->depth * out->indent_size; i++) {
        err = json_write_char(out, ' ');
        if (err != JBSON_OK) return err;
    }
    return JBSON_OK;
}

static jbson_error_t json_write_escaped_string(json_output_t* out, 
                                                const char* str, size_t len) {
    jbson_error_t err = json_write_char(out, '"');
    if (err != JBSON_OK) return err;
    
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)str[i];
        
        switch (c) {
            case '"':  err = json_write_str(out, "\\\""); break;
            case '\\': err = json_write_str(out, "\\\\"); break;
            case '\b': err = json_write_str(out, "\\b"); break;
            case '\f': err = json_write_str(out, "\\f"); break;
            case '\n': err = json_write_str(out, "\\n"); break;
            case '\r': err = json_write_str(out, "\\r"); break;
            case '\t': err = json_write_str(out, "\\t"); break;
            default:
                if (c < 0x20) {
                    /* Control character */
                    char escape[7];
                    snprintf(escape, sizeof(escape), "\\u%04x", c);
                    err = json_write(out, escape, 6);
                } else if (out->escape_unicode && c >= 0x80) {
                    /* Escape non-ASCII */
                    char escape[7];
                    snprintf(escape, sizeof(escape), "\\u%04x", c);
                    err = json_write(out, escape, 6);
                } else {
                    err = json_write_char(out, (char)c);
                }
                break;
        }
        
        if (err != JBSON_OK) return err;
    }
    
    return json_write_char(out, '"');
}

/*============================================================================
 * BSON ELEMENT PARSING
 *===========================================================================*/

/* Forward declaration */
static jbson_error_t parse_document(bson_parser_t* parser, json_output_t* out, bool is_array);

static jbson_error_t parse_cstring(bson_parser_t* parser, const char** out_str, size_t* out_len) {
    const char* start = (const char*)parser->data + parser->pos;
    size_t max_len = REMAINING();
    
    /* Find null terminator */
    size_t len = 0;
    while (len < max_len && start[len] != '\0') {
        len++;
    }
    
    if (len >= max_len) {
        SET_ERROR(JBSON_ERR_BSON_CSTRING);
    }
    
    *out_str = start;
    *out_len = len;
    parser->pos += len + 1; /* Skip string + null */
    return JBSON_OK;
}

static jbson_error_t parse_string(bson_parser_t* parser, const char** out_str, size_t* out_len) {
    CHECK_REMAINING(4);
    
    int32_t len = jbson_read_le32(parser->data + parser->pos);
    parser->pos += 4;
    
    if (len < 1) {
        SET_ERROR(JBSON_ERR_BSON_SIZE);
    }
    
    CHECK_REMAINING((size_t)len);
    
    *out_str = (const char*)parser->data + parser->pos;
    *out_len = (size_t)(len - 1); /* Exclude null terminator */
    
    /* Verify null terminator */
    if (parser->data[parser->pos + len - 1] != '\0') {
        SET_ERROR(JBSON_ERR_BSON_CSTRING);
    }
    
    parser->pos += len;
    return JBSON_OK;
}

static jbson_error_t parse_element_value(bson_parser_t* parser, json_output_t* out, uint8_t type) {
    jbson_error_t err;
    
    switch (type) {
        case JBSON_BSON_DOUBLE: {
            CHECK_REMAINING(8);
            double val = jbson_read_double_le(parser->data + parser->pos);
            parser->pos += 8;
            
            char buf[32];
            if (isnan(val)) {
                snprintf(buf, sizeof(buf), "null"); /* JSON doesn't have NaN */
            } else if (isinf(val)) {
                snprintf(buf, sizeof(buf), "null"); /* JSON doesn't have Infinity */
            } else {
                snprintf(buf, sizeof(buf), "%.17g", val);
            }
            return json_write_str(out, buf);
        }
        
        case JBSON_BSON_STRING: {
            const char* str;
            size_t len;
            err = parse_string(parser, &str, &len);
            if (err != JBSON_OK) return err;
            return json_write_escaped_string(out, str, len);
        }
        
        case JBSON_BSON_DOCUMENT: {
            return parse_document(parser, out, false);
        }
        
        case JBSON_BSON_ARRAY: {
            return parse_document(parser, out, true);
        }
        
        case JBSON_BSON_BINARY: {
            CHECK_REMAINING(5);
            int32_t len = jbson_read_le32(parser->data + parser->pos);
            parser->pos += 4;
            uint8_t subtype = parser->data[parser->pos++];
            
            if (len < 0) SET_ERROR(JBSON_ERR_BSON_SIZE);
            CHECK_REMAINING((size_t)len);
            
            /* Output as Extended JSON */
            err = json_write_str(out, "{\"$binary\":{\"base64\":\"");
            if (err != JBSON_OK) return err;
            
            /* Base64 encode */
            static const char base64_chars[] = 
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            
            const uint8_t* bin = parser->data + parser->pos;
            for (int32_t i = 0; i < len; i += 3) {
                uint32_t n = ((uint32_t)bin[i]) << 16;
                if (i + 1 < len) n |= ((uint32_t)bin[i + 1]) << 8;
                if (i + 2 < len) n |= bin[i + 2];
                
                char b64[5];
                b64[0] = base64_chars[(n >> 18) & 0x3F];
                b64[1] = base64_chars[(n >> 12) & 0x3F];
                b64[2] = (i + 1 < len) ? base64_chars[(n >> 6) & 0x3F] : '=';
                b64[3] = (i + 2 < len) ? base64_chars[n & 0x3F] : '=';
                b64[4] = '\0';
                err = json_write_str(out, b64);
                if (err != JBSON_OK) return err;
            }
            
            parser->pos += len;
            
            char subtype_str[32];
            snprintf(subtype_str, sizeof(subtype_str), "\",\"subType\":\"%02x\"}}", subtype);
            return json_write_str(out, subtype_str);
        }
        
        case JBSON_BSON_UNDEFINED:
            return json_write_str(out, "null");
        
        case JBSON_BSON_OBJECTID: {
            CHECK_REMAINING(12);
            err = json_write_str(out, "{\"$oid\":\"");
            if (err != JBSON_OK) return err;
            
            for (int i = 0; i < 12; i++) {
                char hex[3];
                snprintf(hex, sizeof(hex), "%02x", parser->data[parser->pos + i]);
                err = json_write(out, hex, 2);
                if (err != JBSON_OK) return err;
            }
            parser->pos += 12;
            return json_write_str(out, "\"}");
        }
        
        case JBSON_BSON_BOOL: {
            CHECK_REMAINING(1);
            bool val = parser->data[parser->pos++] != 0;
            return json_write_str(out, val ? "true" : "false");
        }
        
        case JBSON_BSON_DATETIME: {
            CHECK_REMAINING(8);
            int64_t ms = jbson_read_le64(parser->data + parser->pos);
            parser->pos += 8;
            
            char buf[64];
            snprintf(buf, sizeof(buf), "{\"$date\":{\"$numberLong\":\"%" PRId64 "\"}}", ms);
            return json_write_str(out, buf);
        }
        
        case JBSON_BSON_NULL:
            return json_write_str(out, "null");
        
        case JBSON_BSON_REGEX: {
            const char* pattern;
            const char* options;
            size_t pattern_len, options_len;
            
            err = parse_cstring(parser, &pattern, &pattern_len);
            if (err != JBSON_OK) return err;
            err = parse_cstring(parser, &options, &options_len);
            if (err != JBSON_OK) return err;
            
            err = json_write_str(out, "{\"$regularExpression\":{\"pattern\":");
            if (err != JBSON_OK) return err;
            err = json_write_escaped_string(out, pattern, pattern_len);
            if (err != JBSON_OK) return err;
            err = json_write_str(out, ",\"options\":");
            if (err != JBSON_OK) return err;
            err = json_write_escaped_string(out, options, options_len);
            if (err != JBSON_OK) return err;
            return json_write_str(out, "}}");
        }
        
        case JBSON_BSON_JAVASCRIPT: {
            const char* code;
            size_t len;
            err = parse_string(parser, &code, &len);
            if (err != JBSON_OK) return err;
            
            err = json_write_str(out, "{\"$code\":");
            if (err != JBSON_OK) return err;
            err = json_write_escaped_string(out, code, len);
            if (err != JBSON_OK) return err;
            return json_write_str(out, "}");
        }
        
        case JBSON_BSON_INT32: {
            CHECK_REMAINING(4);
            int32_t val = jbson_read_le32(parser->data + parser->pos);
            parser->pos += 4;
            
            char buf[16];
            snprintf(buf, sizeof(buf), "%" PRId32, val);
            return json_write_str(out, buf);
        }
        
        case JBSON_BSON_TIMESTAMP: {
            CHECK_REMAINING(8);
            uint32_t inc = (uint32_t)jbson_read_le32(parser->data + parser->pos);
            uint32_t ts = (uint32_t)jbson_read_le32(parser->data + parser->pos + 4);
            parser->pos += 8;
            
            char buf[64];
            snprintf(buf, sizeof(buf), 
                     "{\"$timestamp\":{\"t\":%u,\"i\":%u}}", ts, inc);
            return json_write_str(out, buf);
        }
        
        case JBSON_BSON_INT64: {
            CHECK_REMAINING(8);
            int64_t val = jbson_read_le64(parser->data + parser->pos);
            parser->pos += 8;
            
            char buf[32];
            snprintf(buf, sizeof(buf), "%" PRId64, val);
            return json_write_str(out, buf);
        }
        
        case JBSON_BSON_DECIMAL128: {
            CHECK_REMAINING(16);
            err = json_write_str(out, "{\"$numberDecimal\":\"");
            if (err != JBSON_OK) return err;
            
            /* Output as hex for now (full decimal128 parsing is complex) */
            for (int i = 0; i < 16; i++) {
                char hex[3];
                snprintf(hex, sizeof(hex), "%02x", parser->data[parser->pos + i]);
                err = json_write(out, hex, 2);
                if (err != JBSON_OK) return err;
            }
            parser->pos += 16;
            return json_write_str(out, "\"}");
        }
        
        case JBSON_BSON_MINKEY:
            return json_write_str(out, "{\"$minKey\":1}");
        
        case JBSON_BSON_MAXKEY:
            return json_write_str(out, "{\"$maxKey\":1}");
        
        default:
            SET_ERROR(JBSON_ERR_BSON_TYPE);
    }
}

static jbson_error_t parse_document(bson_parser_t* parser, json_output_t* out, bool is_array) {
    CHECK_REMAINING(5); /* Minimum: size (4) + null (1) */
    
    /* Read document size */
    int32_t doc_size = jbson_read_le32(parser->data + parser->pos);
    
    if (doc_size < JBSON_MIN_BSON_SIZE || (size_t)doc_size > REMAINING()) {
        SET_ERROR(JBSON_ERR_BSON_SIZE);
    }
    
    size_t doc_start = parser->pos;
    size_t doc_end = doc_start + doc_size;
    parser->pos += 4;
    
    /* Increase depth */
    if (++parser->depth > JBSON_MAX_DEPTH) {
        SET_ERROR(JBSON_ERR_JSON_DEPTH);
    }
    
    /* Open bracket */
    jbson_error_t err = json_write_char(out, is_array ? '[' : '{');
    if (err != JBSON_OK) return err;
    out->depth++;
    
    bool first = true;
    
    /* Parse elements */
    while (parser->pos < doc_end - 1) {
        if (parser->data[parser->pos] == 0x00) {
            break; /* End of document */
        }
        
        if (!first) {
            err = json_write_char(out, ',');
            if (err != JBSON_OK) return err;
        }
        err = json_write_newline(out);
        if (err != JBSON_OK) return err;
        first = false;
        
        /* Read element type */
        uint8_t type = parser->data[parser->pos++];
        
        /* Read element key */
        const char* key;
        size_t key_len;
        err = parse_cstring(parser, &key, &key_len);
        if (err != JBSON_OK) return err;
        
        /* Write key (for objects) */
        if (!is_array) {
            err = json_write_escaped_string(out, key, key_len);
            if (err != JBSON_OK) return err;
            err = json_write_char(out, ':');
            if (err != JBSON_OK) return err;
            if (out->pretty) {
                err = json_write_char(out, ' ');
                if (err != JBSON_OK) return err;
            }
        }
        
        /* Parse and write value */
        err = parse_element_value(parser, out, type);
        if (err != JBSON_OK) return err;
    }
    
    /* Verify null terminator */
    if (parser->pos >= doc_end || parser->data[parser->pos] != 0x00) {
        SET_ERROR(JBSON_ERR_BSON_INVALID);
    }
    parser->pos++; /* Skip null terminator */
    
    /* Close bracket */
    out->depth--;
    if (!first) {
        err = json_write_newline(out);
        if (err != JBSON_OK) return err;
    }
    err = json_write_char(out, is_array ? ']' : '}');
    if (err != JBSON_OK) return err;
    
    parser->depth--;
    return JBSON_OK;
}

/*============================================================================
 * PUBLIC FUNCTIONS
 *===========================================================================*/

jbson_error_t bson_parse_to_json(
    bson_parser_t* parser,
    jbson_buffer_t* output,
    const jbson_bson_options_t* options)
{
    json_output_t out;
    out.buf = output;
    out.pretty = options ? options->pretty_print : false;
    out.indent_size = options ? (options->indent_size ? options->indent_size : 2) : 2;
    out.depth = 0;
    out.escape_unicode = options ? options->escape_unicode : false;
    
    jbson_error_t err = parse_document(parser, &out, false);
    if (err != JBSON_OK) {
        parser->error = err;
        return err;
    }
    
    /* Null-terminate the JSON string */
    err = jbson_buffer_append_byte(output, 0x00);
    if (err != JBSON_OK) {
        parser->error = err;
        return err;
    }
    
    return JBSON_OK;
}

jbson_error_t bson_parser_validate(bson_parser_t* parser) {
    if (parser->data_len < JBSON_MIN_BSON_SIZE) {
        parser->error = JBSON_ERR_BSON_SIZE;
        parser->error_offset = 0;
        return parser->error;
    }
    
    int32_t doc_size = jbson_read_le32(parser->data);
    
    if (doc_size < JBSON_MIN_BSON_SIZE || (size_t)doc_size > parser->data_len) {
        parser->error = JBSON_ERR_BSON_SIZE;
        parser->error_offset = 0;
        return parser->error;
    }
    
    /* Check null terminator */
    if (parser->data[doc_size - 1] != 0x00) {
        parser->error = JBSON_ERR_BSON_INVALID;
        parser->error_offset = doc_size - 1;
        return parser->error;
    }
    
    /* Full validation would walk through all elements */
    /* For now, basic structure check is sufficient */
    return JBSON_OK;
}
