cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)

project(protoc-gen-unreal-grpc
    VERSION 0.4.3
    DESCRIPTION "Standalone protoc plugin generating Unreal Engine C++ wrappers for gRPC and Protobuf"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build protoc-gen-unreal-grpc tests" ON)

find_package(protobuf CONFIG QUIET)
if(NOT protobuf_FOUND)
    find_package(Protobuf CONFIG QUIET)
endif()
if(NOT protobuf_FOUND AND NOT Protobuf_FOUND)
    find_package(Protobuf REQUIRED)
endif()

add_executable(protoc-gen-unreal_grpc
    src/main.cpp
    src/generator.h
    src/generator.cpp
    src/options.h
    src/options.cpp
    src/naming.h
    src/naming.cpp
)

if(TARGET protobuf::libprotoc)
    target_link_libraries(protoc-gen-unreal_grpc PRIVATE
        protobuf::libprotoc
        protobuf::libprotobuf
    )
else()
    target_include_directories(protoc-gen-unreal_grpc PRIVATE ${Protobuf_INCLUDE_DIRS})
    target_link_libraries(protoc-gen-unreal_grpc PRIVATE
        ${Protobuf_PROTOC_LIBRARIES}
        ${Protobuf_LIBRARIES}
    )
endif()

if(MSVC)
    target_compile_options(protoc-gen-unreal_grpc PRIVATE /W4 /permissive-)
else()
    target_compile_options(protoc-gen-unreal_grpc PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GNUInstallDirs)
install(TARGETS protoc-gen-unreal_grpc RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(BUILD_TESTING)
    enable_testing()
    find_program(PROTOC_EXECUTABLE NAMES protoc
        HINTS
            "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/tools/protobuf"
            "${Protobuf_DIR}/../../tools/protobuf"
            "${Protobuf_DIR}/../../bin"
            "${CMAKE_PREFIX_PATH}/bin"
    )
    if(PROTOC_EXECUTABLE)
        add_test(
            NAME generate_sample_protos
            COMMAND ${CMAKE_COMMAND}
                -DPROTOC=${PROTOC_EXECUTABLE}
                -DPLUGIN=$<TARGET_FILE:protoc-gen-unreal_grpc>
                -DPROTO_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/protos
                -DOUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/test_out
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_plugin_test.cmake
        )
    endif()
endif()
