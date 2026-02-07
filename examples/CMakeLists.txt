# Examples CMakeLists.txt

# C example
add_executable(basic_usage basic_usage.c)
target_link_libraries(basic_usage PRIVATE jbson_static)

# C++ example (if enabled)
if(JBSON_ENABLE_CXX)
    add_executable(cpp_example cpp_example.cpp)
    target_link_libraries(cpp_example PRIVATE jbson_static)
endif()
