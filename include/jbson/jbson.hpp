#ifndef JBSON_HPP
#define JBSON_HPP

/**
 * @file jbson.hpp
 * @brief C++20 wrapper for libjbson
 * 
 * Provides ergonomic C++ interface with:
 *   - RAII memory management via Buffer class
 *   - Result type for error handling (C++20 compatible)
 *   - std::span and std::string_view for views
 *   - Designated initializers for options
 */

#include "jbson.h"

#include <span>
#include <string>
#include <string_view>
#include <optional>
#include <memory>
#include <cstdint>
#include <variant>
#include <functional>

namespace jbson {

//============================================================================
// Error Type
//============================================================================

/**
 * Strongly-typed error codes.
 */
enum class Error : int {
    Ok                  = JBSON_OK,
    NoMemory            = JBSON_ERR_NOMEM,
    BufferTooSmall      = JBSON_ERR_BUFFER_TOO_SMALL,
    JsonInvalid         = JBSON_ERR_JSON_INVALID,
    JsonUnexpected      = JBSON_ERR_JSON_UNEXPECTED,
    JsonUnterminated    = JBSON_ERR_JSON_UNTERMINATED,
    JsonNumber          = JBSON_ERR_JSON_NUMBER,
    JsonEscape          = JBSON_ERR_JSON_ESCAPE,
    JsonUtf8            = JBSON_ERR_JSON_UTF8,
    JsonDepth           = JBSON_ERR_JSON_DEPTH,
    JsonKey             = JBSON_ERR_JSON_KEY,
    JsonEmpty           = JBSON_ERR_JSON_EMPTY,
    JsonTrailing        = JBSON_ERR_JSON_TRAILING,
    BsonInvalid         = JBSON_ERR_BSON_INVALID,
    BsonSize            = JBSON_ERR_BSON_SIZE,
    BsonType            = JBSON_ERR_BSON_TYPE,
    BsonTruncated       = JBSON_ERR_BSON_TRUNCATED,
    BsonCstring         = JBSON_ERR_BSON_CSTRING,
    BsonKey             = JBSON_ERR_BSON_KEY,
    Overflow            = JBSON_ERR_OVERFLOW,
    Unsupported         = JBSON_ERR_UNSUPPORTED,
    NullParam           = JBSON_ERR_NULL_PARAM,
    InvalidParam        = JBSON_ERR_INVALID_PARAM,
};

/**
 * Get human-readable error message.
 */
[[nodiscard]] inline std::string_view to_string(Error e) noexcept {
    return jbson_error_string(static_cast<jbson_error_t>(e));
}

//============================================================================
// Error Info
//============================================================================

/**
 * Detailed error information including location.
 */
struct ErrorInfo {
    Error  code{Error::Ok};   ///< Error code
    size_t offset{0};         ///< Byte offset where error occurred
    
    /**
     * Get error message.
     */
    [[nodiscard]] std::string_view message() const noexcept {
        return to_string(code);
    }
    
    [[nodiscard]] explicit operator bool() const noexcept {
        return code != Error::Ok;
    }
};

//============================================================================
// RAII Buffer Wrapper
//============================================================================

/**
 * RAII wrapper for heap-allocated conversion results.
 * Automatically frees memory on destruction.
 */
class Buffer {
public:
    Buffer() noexcept = default;
    
    Buffer(uint8_t* data, size_t size) noexcept
        : data_(data), size_(size) {}
    
    ~Buffer() {
        if (data_) jbson_free(data_);
    }
    
    Buffer(Buffer&& other) noexcept
        : data_(other.data_), size_(other.size_) {
        other.data_ = nullptr;
        other.size_ = 0;
    }
    
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            if (data_) jbson_free(data_);
            data_ = other.data_;
            size_ = other.size_;
            other.data_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }
    
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    
    /**
     * Get span view of buffer.
     */
    [[nodiscard]] std::span<const uint8_t> span() const noexcept {
        return {data_, size_};
    }
    
    /**
     * Get raw data pointer.
     */
    [[nodiscard]] const uint8_t* data() const noexcept { return data_; }
    
    /**
     * Get buffer size in bytes.
     */
    [[nodiscard]] size_t size() const noexcept { return size_; }
    
    /**
     * Check if buffer is empty.
     */
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    
    /**
     * For BSON→JSON result: get as string_view.
     */
    [[nodiscard]] std::string_view as_string() const noexcept {
        if (size_ == 0) return {};
        return {reinterpret_cast<const char*>(data_), size_ - 1};
    }
    
    /**
     * Release ownership of buffer.
     */
    [[nodiscard]] uint8_t* release() noexcept {
        uint8_t* p = data_;
        data_ = nullptr;
        size_ = 0;
        return p;
    }
    
    /**
     * Check if buffer contains valid data.
     */
    [[nodiscard]] explicit operator bool() const noexcept {
        return data_ != nullptr && size_ > 0;
    }

private:
    uint8_t* data_{nullptr};
    size_t size_{0};
};

//============================================================================
// Result Type (C++20 compatible alternative to std::expected)
//============================================================================

/**
 * Result type that holds either a value or an error.
 */
template<typename T>
class Result {
public:
    Result(T value) noexcept : data_(std::move(value)) {}
    Result(ErrorInfo error) noexcept : data_(error) {}
    
    [[nodiscard]] bool has_value() const noexcept {
        return std::holds_alternative<T>(data_);
    }
    
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
    
    [[nodiscard]] T& value() & { return std::get<T>(data_); }
    [[nodiscard]] const T& value() const& { return std::get<T>(data_); }
    [[nodiscard]] T&& value() && { return std::get<T>(std::move(data_)); }
    
    [[nodiscard]] T* operator->() { return &std::get<T>(data_); }
    [[nodiscard]] const T* operator->() const { return &std::get<T>(data_); }
    [[nodiscard]] T& operator*() & { return std::get<T>(data_); }
    [[nodiscard]] const T& operator*() const& { return std::get<T>(data_); }
    
    [[nodiscard]] ErrorInfo error() const noexcept {
        if (auto* e = std::get_if<ErrorInfo>(&data_)) return *e;
        return ErrorInfo{};
    }
    
    template<typename F>
    auto transform(F&& f) const -> Result<std::invoke_result_t<F, const T&>> {
        if (has_value()) {
            return Result<std::invoke_result_t<F, const T&>>(f(value()));
        }
        return error();
    }
    
    template<typename F>
    Result& or_else(F&& f) {
        if (!has_value()) f(error());
        return *this;
    }
    
private:
    std::variant<T, ErrorInfo> data_;
};

/**
 * Specialization for void result.
 */
template<>
class Result<void> {
public:
    Result() noexcept : error_{} {}
    Result(ErrorInfo error) noexcept : error_(error) {}
    
    [[nodiscard]] bool has_value() const noexcept {
        return error_.code == Error::Ok;
    }
    
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
    
    [[nodiscard]] ErrorInfo error() const noexcept { return error_; }
    
private:
    ErrorInfo error_;
};

//============================================================================
// Options
//============================================================================

/**
 * Options for JSON to BSON conversion.
 */
struct JsonOptions {
    size_t max_depth            = 128;
    size_t max_string_len       = 16 * 1024 * 1024;
    bool   allow_comments       = false;
    bool   allow_trailing_comma = false;
    bool   allow_nan_inf        = false;
    
    [[nodiscard]] jbson_json_options_t to_c() const noexcept {
        return {max_depth, max_string_len, allow_comments, 
                allow_trailing_comma, allow_nan_inf};
    }
};

/**
 * Options for BSON to JSON conversion.
 */
struct BsonOptions {
    bool   relaxed_mode   = false;
    bool   pretty_print   = false;
    size_t indent_size    = 2;
    bool   escape_unicode = false;
    
    [[nodiscard]] jbson_bson_options_t to_c() const noexcept {
        return {relaxed_mode, pretty_print, indent_size, escape_unicode};
    }
};

//============================================================================
// Core Conversion Functions
//============================================================================

/**
 * Convert JSON string to BSON document.
 */
[[nodiscard]] inline Result<Buffer> 
json_to_bson(std::string_view json, const JsonOptions& opts = {}) noexcept {
    auto c_opts = opts.to_c();
    auto result = jbson_json_to_bson(json.data(), json.size(), &c_opts);
    
    if (result.error != JBSON_OK) {
        return ErrorInfo{static_cast<Error>(result.error), result.error_offset};
    }
    
    return Buffer{result.data, result.size};
}

/**
 * Convert BSON document to JSON string.
 */
[[nodiscard]] inline Result<Buffer>
bson_to_json(std::span<const uint8_t> bson, const BsonOptions& opts = {}) noexcept {
    auto c_opts = opts.to_c();
    auto result = jbson_bson_to_json(bson.data(), bson.size(), &c_opts);
    
    if (result.error != JBSON_OK) {
        return ErrorInfo{static_cast<Error>(result.error), result.error_offset};
    }
    
    return Buffer{result.data, result.size};
}

/**
 * Convenience: Convert BSON to std::string directly.
 */
[[nodiscard]] inline Result<std::string>
bson_to_string(std::span<const uint8_t> bson, const BsonOptions& opts = {}) noexcept {
    auto result = bson_to_json(bson, opts);
    if (!result) return result.error();
    return std::string(result->as_string());
}

//============================================================================
// Validation
//============================================================================

/**
 * Validate JSON syntax without converting.
 */
[[nodiscard]] inline Result<void>
validate_json(std::string_view json) noexcept {
    size_t offset = 0;
    auto err = jbson_validate_json(json.data(), json.size(), &offset);
    if (err != JBSON_OK) {
        return ErrorInfo{static_cast<Error>(err), offset};
    }
    return {};
}

/**
 * Validate BSON structure without converting.
 */
[[nodiscard]] inline Result<void>
validate_bson(std::span<const uint8_t> bson) noexcept {
    size_t offset = 0;
    auto err = jbson_validate_bson(bson.data(), bson.size(), &offset);
    if (err != JBSON_OK) {
        return ErrorInfo{static_cast<Error>(err), offset};
    }
    return {};
}

//============================================================================
// Version
//============================================================================

/**
 * Get library version string.
 */
[[nodiscard]] inline std::string_view version() noexcept {
    return jbson_version();
}

/**
 * Get library version numbers.
 */
inline void version_numbers(int& major, int& minor, int& patch) noexcept {
    jbson_version_numbers(&major, &minor, &patch);
}

} // namespace jbson

#endif // JBSON_HPP
