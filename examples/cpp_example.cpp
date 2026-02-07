/**
 * @file cpp_example.cpp
 * @brief C++20 wrapper usage example for libjbson
 */

#include <iostream>
#include <iomanip>
#include <jbson/jbson.hpp>

int main() {
    std::cout << "libjbson " << jbson::version() << " - C++ Example\n";
    std::cout << std::string(50, '=') << "\n\n";
    
    //------------------------------------------------------------------------
    // Example 1: Basic JSON to BSON conversion
    //------------------------------------------------------------------------
    std::cout << "1. Basic JSON to BSON Conversion\n";
    std::cout << std::string(35, '-') << "\n";
    
    constexpr std::string_view json = R"({
        "name": "Bob",
        "age": 25,
        "skills": ["C++", "Rust", "Python"],
        "metadata": {
            "created": "2024-01-15",
            "version": 1
        }
    })";
    
    std::cout << "Input JSON:\n" << json << "\n\n";
    
    auto bson_result = jbson::json_to_bson(json);
    
    if (!bson_result) {
        std::cerr << "Error: " << bson_result.error().message() 
                  << " at offset " << bson_result.error().offset << '\n';
        return 1;
    }
    
    std::cout << "BSON size: " << bson_result->size() << " bytes\n";
    std::cout << "BSON hex: ";
    for (size_t i = 0; i < std::min<size_t>(32, bson_result->size()); i++) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') 
                  << static_cast<int>(bson_result->span()[i]) << ' ';
    }
    if (bson_result->size() > 32) std::cout << "...";
    std::cout << std::dec << "\n\n";
    
    //------------------------------------------------------------------------
    // Example 2: BSON to JSON with options
    //------------------------------------------------------------------------
    std::cout << "2. BSON to JSON with Pretty Print\n";
    std::cout << std::string(35, '-') << "\n";
    
    jbson::BsonOptions opts;
    opts.pretty_print = true;
    opts.indent_size = 4;
    
    auto json_result = jbson::bson_to_json(bson_result->span(), opts);
    
    if (json_result) {
        std::cout << "Output JSON:\n" << json_result->as_string() << "\n\n";
    }
    
    //------------------------------------------------------------------------
    // Example 3: Error handling with Result type
    //------------------------------------------------------------------------
    std::cout << "3. Error Handling\n";
    std::cout << std::string(35, '-') << "\n";
    
    auto test_result = jbson::json_to_bson(R"({"test": 123})");
    if (test_result) {
        std::cout << "Conversion succeeded, size: " << test_result->size() << " bytes\n";
        
        auto roundtrip = jbson::bson_to_json(test_result->span());
        if (roundtrip) {
            std::cout << "Roundtrip result: " << roundtrip->as_string() << "\n";
        }
    }
    
    // Error case
    auto bad_result = jbson::json_to_bson("{invalid json}");
    if (!bad_result) {
        std::cout << "Expected error: " << bad_result.error().message() << '\n';
    }
    
    std::cout << "\n";
    
    //------------------------------------------------------------------------
    // Example 4: Validation
    //------------------------------------------------------------------------
    std::cout << "4. Validation\n";
    std::cout << std::string(35, '-') << "\n";
    
    auto valid_result = jbson::validate_json(R"({"valid": true})");
    std::cout << "'{\"valid\": true}' is " 
              << (valid_result.has_value() ? "valid" : "invalid") << "\n";
    
    auto invalid_result = jbson::validate_json(R"({invalid json})");
    std::cout << "'{invalid json}' is " 
              << (invalid_result.has_value() ? "valid" : "invalid");
    if (!invalid_result) {
        std::cout << " (error at offset " << invalid_result.error().offset << ")";
    }
    std::cout << "\n\n";
    
    //------------------------------------------------------------------------
    // Example 5: Direct string conversion
    //------------------------------------------------------------------------
    std::cout << "5. Direct to std::string\n";
    std::cout << std::string(35, '-') << "\n";
    
    auto str_result = jbson::bson_to_string(bson_result->span());
    if (str_result) {
        std::cout << "As std::string (length " << str_result->length() << "):\n";
        std::cout << *str_result << "\n";
    }
    
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "All examples completed successfully!\n";
    
    return 0;
}
