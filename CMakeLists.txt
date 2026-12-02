cmake_minimum_required(VERSION 3.24)
project(metarpc_cppctrader VERSION 0.1.0 LANGUAGES CXX)

# Tests and examples are built only when this is the main project, not when you add it to yours.
set(CPPCTRADER_IS_MAIN OFF)
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CPPCTRADER_IS_MAIN ON)
    if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()
endif()
option(CPPCTRADER_BUILD_TESTS "Build the offline tests" ${CPPCTRADER_IS_MAIN})
option(CPPCTRADER_BUILD_EXAMPLES "Build the examples" ${CPPCTRADER_IS_MAIN})
option(METARPC_USE_PKG_CONFIG "Find gRPC and protobuf with pkg-config only" OFF)

# ---------------------------------------------------------------- gRPC and protobuf
# First their CMake packages, then pkg-config (Debian and Ubuntu do not ship every CMake package).

set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON)  # a project that adds this one must see the targets too
find_package(Threads REQUIRED)
if (NOT METARPC_USE_PKG_CONFIG)
    find_package(Protobuf CONFIG QUIET)
    if (Protobuf_FOUND)
        find_package(gRPC CONFIG QUIET)
    endif()
endif()
if (TARGET gRPC::grpc++ AND TARGET protobuf::libprotobuf)
    set(CPPCTRADER_LIBS gRPC::grpc++ protobuf::libprotobuf)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(METARPC_GRPCPP REQUIRED IMPORTED_TARGET GLOBAL grpc++)
    pkg_check_modules(METARPC_PROTOBUF REQUIRED IMPORTED_TARGET GLOBAL protobuf)
    set(CPPCTRADER_LIBS PkgConfig::METARPC_GRPCPP PkgConfig::METARPC_PROTOBUF)
endif()

if (TARGET protobuf::protoc AND NOT METARPC_USE_PKG_CONFIG)
    set(CPPCTRADER_PROTOC $<TARGET_FILE:protobuf::protoc>)
else()
    find_program(METARPC_PROTOC protoc REQUIRED)
    set(CPPCTRADER_PROTOC ${METARPC_PROTOC})
endif()
if (TARGET gRPC::grpc_cpp_plugin AND NOT METARPC_USE_PKG_CONFIG)
    set(CPPCTRADER_PLUGIN $<TARGET_FILE:gRPC::grpc_cpp_plugin>)
else()
    find_program(METARPC_GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)
    set(CPPCTRADER_PLUGIN ${METARPC_GRPC_CPP_PLUGIN})
endif()

# ---------------------------------------------------------------- stubs
# Generated at build time by your own protoc. Generated C++ works with one protobuf version only, so it is not in this repository.

set(CPPCTRADER_PROTO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/proto)
set(CPPCTRADER_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${CPPCTRADER_GEN_DIR})
set(CPPCTRADER_STUBS
    ${CPPCTRADER_GEN_DIR}/ctrader.pb.cc ${CPPCTRADER_GEN_DIR}/ctrader.pb.h
    ${CPPCTRADER_GEN_DIR}/ctrader.grpc.pb.cc ${CPPCTRADER_GEN_DIR}/ctrader.grpc.pb.h)
add_custom_command(
    OUTPUT ${CPPCTRADER_STUBS}
    COMMAND ${CPPCTRADER_PROTOC} -I ${CPPCTRADER_PROTO_DIR} --cpp_out=${CPPCTRADER_GEN_DIR} --grpc_out=${CPPCTRADER_GEN_DIR}
            --plugin=protoc-gen-grpc=${CPPCTRADER_PLUGIN} ctrader.proto
    DEPENDS ${CPPCTRADER_PROTO_DIR}/ctrader.proto
    COMMENT "Generating the cTrader gRPC stubs"
    VERBATIM)

# ---------------------------------------------------------------- library

add_library(metarpc_cppctrader STATIC
    src/ctrader_common.cpp
    src/ctrader_account.cpp   # low layer
    src/ctrader_service.cpp   # middle layer
    src/ctrader_sugar.cpp     # top layer
    ${CPPCTRADER_STUBS})
add_library(metarpc::cppctrader ALIAS metarpc_cppctrader)
target_compile_features(metarpc_cppctrader PUBLIC cxx_std_17)
target_include_directories(metarpc_cppctrader
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CPPCTRADER_GEN_DIR}
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(metarpc_cppctrader PUBLIC ${CPPCTRADER_LIBS} Threads::Threads)
if (NOT MSVC)
    target_compile_options(metarpc_cppctrader PRIVATE -Wall -Wextra -Wno-unused-parameter)
    set_source_files_properties(${CPPCTRADER_GEN_DIR}/ctrader.pb.cc ${CPPCTRADER_GEN_DIR}/ctrader.grpc.pb.cc PROPERTIES COMPILE_OPTIONS "-w")
endif()

# ---------------------------------------------------------------- examples

# The browser sign-in needs an HTTPS client. The examples use libcurl when it is there; the library itself does not.
if (CPPCTRADER_BUILD_TESTS OR CPPCTRADER_BUILD_EXAMPLES)
    find_package(CURL QUIET)
endif()

if (CPPCTRADER_BUILD_EXAMPLES)
    foreach(example quickstart streaming trading low_level)
        add_executable(${example} examples/${example}.cpp)
        target_link_libraries(${example} PRIVATE metarpc_cppctrader)
        if (CURL_FOUND)
            target_link_libraries(${example} PRIVATE CURL::libcurl)
            target_compile_definitions(${example} PRIVATE METARPC_EXAMPLES_HAVE_CURL)
        endif()
    endforeach()
endif()

# ---------------------------------------------------------------- tests: a fake service in the test process, nothing leaves this machine

if (CPPCTRADER_BUILD_TESTS)
    enable_testing()
    add_executable(test_ctrader
        tests/test_ctrader.cpp tests/test_wire.cpp tests/test_examples.cpp
        examples/quickstart.cpp examples/streaming.cpp examples/trading.cpp examples/low_level.cpp)
    target_compile_definitions(test_ctrader PRIVATE METARPC_EXAMPLES_NO_MAIN)
    target_include_directories(test_ctrader PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples)
    target_link_libraries(test_ctrader PRIVATE metarpc_cppctrader)
    if (WIN32)
        target_link_libraries(test_ctrader PRIVATE ws2_32)
    endif()
    if (NOT MSVC)
        target_compile_options(test_ctrader PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
    if (CURL_FOUND)
        target_link_libraries(test_ctrader PRIVATE CURL::libcurl)
        target_compile_definitions(test_ctrader PRIVATE METARPC_EXAMPLES_HAVE_CURL)
    endif()
    add_test(NAME ctrader COMMAND test_ctrader)
    set_tests_properties(ctrader PROPERTIES TIMEOUT 900)

    add_executable(test_globals tests/test_globals.cpp)  # what happens at the end of a program needs a program of its own
    target_link_libraries(test_globals PRIVATE metarpc_cppctrader)
    add_test(NAME globals COMMAND test_globals)
    set_tests_properties(globals PROPERTIES TIMEOUT 120)
endif()
