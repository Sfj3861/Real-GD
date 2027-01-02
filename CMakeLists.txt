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
    if (DEFINED ENV{LITERT_SDK_ROOT})
        target_include_directories(${PROJECT_NAME} PRIVATE "$ENV{LITERT_SDK_ROOT}")
    else()
        message(FATAL_ERROR "LITERT_SDK_ROOT was not configured by the Android workflow.")
    endif()
endif()
