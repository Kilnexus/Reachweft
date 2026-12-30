cmake_minimum_required(VERSION 3.16)
project(GraphReachabilityConsumer LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
include(CTest)

find_package(GraphReachability 0.1.0 EXACT CONFIG REQUIRED)

add_executable(graph_consumer main.c)
target_link_libraries(graph_consumer PRIVATE GraphReachability::GraphReachability)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(graph_consumer PRIVATE
        -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
endif()
add_test(NAME consumer.graph COMMAND graph_consumer)
