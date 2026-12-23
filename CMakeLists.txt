cmake_minimum_required(VERSION 3.16)
project(allocator_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(lab_headers INTERFACE)
target_include_directories(lab_headers INTERFACE include)

add_executable(allocator_lab main.cpp)
target_link_libraries(allocator_lab PRIVATE lab_headers)

enable_testing()
add_executable(test_allocator test_allocator.cpp)
target_link_libraries(test_allocator PRIVATE lab_headers)
target_compile_options(test_allocator PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/UNDEBUG> $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-UNDEBUG>)
add_test(NAME allocator COMMAND test_allocator)

if(MSVC)
  target_compile_options(allocator_lab PRIVATE /W4)
else()
  target_compile_options(allocator_lab PRIVATE -Wall -Wextra -pedantic)
endif()

install(TARGETS allocator_lab RUNTIME DESTINATION bin)
