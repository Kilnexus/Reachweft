cmake_minimum_required(VERSION 3.16)
project(GraphReachability VERSION 0.1.0 LANGUAGES C)

# This repository is named Reachweft.  The CMake package, target, header path
# and C symbol names retain the GraphReachability 0.1.0 interface.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(GraphReachability STATIC src/reachability.c)
add_library(GraphReachability::GraphReachability ALIAS GraphReachability)
target_compile_features(GraphReachability PUBLIC c_std_11)
target_include_directories(GraphReachability PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(GraphReachability PRIVATE
        -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(reachweft_test tests/test_reachability.c)
        target_link_libraries(reachweft_test PRIVATE
            GraphReachability::GraphReachability)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(reachweft_test PRIVATE
                -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
        endif()
        add_test(NAME reachweft.test COMMAND reachweft_test)
    endif()
endif()

set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/GraphReachability")
install(TARGETS GraphReachability EXPORT GraphReachabilityTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES include/graph-reachability/reachability.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/graph-reachability")
install(EXPORT GraphReachabilityTargets NAMESPACE GraphReachability::
    DESTINATION "${package_dir}")
configure_package_config_file(cmake/GraphReachabilityConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/GraphReachabilityConfig.cmake"
    INSTALL_DESTINATION "${package_dir}")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/GraphReachabilityConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY ExactVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/GraphReachabilityConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/GraphReachabilityConfigVersion.cmake"
    DESTINATION "${package_dir}")
