cmake_minimum_required(VERSION 3.29)
project(RealDash VERSION 0.6.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Install the Geode SDK and configure the environment.")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    src/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})
setup_geode_mod(${PROJECT_NAME})

if (ANDROID)
    target_link_libraries(${PROJECT_NAME} GLESv2 dl)

    set(LITERT_GENERATED_INCLUDE "${CMAKE_CURRENT_BINARY_DIR}/litert-generated")
    file(MAKE_DIRECTORY "${LITERT_GENERATED_INCLUDE}/litert/build_common")
    file(WRITE "${LITERT_GENERATED_INCLUDE}/litert/build_common/build_config.h"
"#ifndef LITERT_BUILD_COMMON_BUILD_CONFIG_H_\n#define LITERT_BUILD_COMMON_BUILD_CONFIG_H_\n#define LITERT_BUILD_CONFIG_DISABLE_GPU 0\n#define LITERT_BUILD_CONFIG_DISABLE_NPU 1\n#endif\n")

    target_compile_definitions(${PROJECT_NAME} PRIVATE LITERT_NO_ABSL=1)\n\n    target_include_directories(${PROJECT_NAME} PRIVATE
        "${LITERT_GENERATED_INCLUDE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/litert/include"
    )
endif()
