# Tests CMakeLists.txt

# Test sources
add_executable(test_json_to_bson test_json_to_bson.c)
target_link_libraries(test_json_to_bson PRIVATE jbson_static)
add_test(NAME test_json_to_bson COMMAND test_json_to_bson)

add_executable(test_bson_to_json test_bson_to_json.c)
target_link_libraries(test_bson_to_json PRIVATE jbson_static)
add_test(NAME test_bson_to_json COMMAND test_bson_to_json)

add_executable(test_roundtrip test_roundtrip.c)
target_link_libraries(test_roundtrip PRIVATE jbson_static)
add_test(NAME test_roundtrip COMMAND test_roundtrip)

# C++ wrapper tests
if(JBSON_ENABLE_CXX)
    add_executable(test_cpp_wrapper test_cpp_wrapper.cpp)
    target_link_libraries(test_cpp_wrapper PRIVATE jbson_static)
    add_test(NAME test_cpp_wrapper COMMAND test_cpp_wrapper)
endif()
