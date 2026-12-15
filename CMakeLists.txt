cmake_minimum_required(VERSION 3.16)
project(bugcatcher_reporter VERSION 0.1.0 LANGUAGES CXX)

option(BUGCATCHER_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})
option(BUGCATCHER_BUILD_EXAMPLES "Build the desktop example" ${PROJECT_IS_TOP_LEVEL})
option(BUGCATCHER_WITH_CURL "Build the libcurl transport (bugcatcher::curl) when libcurl is found" ON)

# --- core: portable C++17, no platform or network dependency --------------------------------------
add_library(bugcatcher_core
    src/Reporter.cpp
    src/encoding/JsonStringEscaper.cpp
    src/encoding/ReportEncoder.cpp
    src/encoding/TraceSerializer.cpp
    src/encoding/Utf8.cpp
)
add_library(bugcatcher::core ALIAS bugcatcher_core)
target_include_directories(bugcatcher_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(bugcatcher_core PUBLIC cxx_std_17)
if(PROJECT_IS_TOP_LEVEL AND NOT MSVC)
    target_compile_options(bugcatcher_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Werror)
endif()

# --- curl adapter (optional) -----------------------------------------------------------------------
if(BUGCATCHER_WITH_CURL)
    find_package(CURL QUIET)
    if(CURL_FOUND)
        add_library(bugcatcher_curl curl/src/CurlHttpTransport.cpp)
        add_library(bugcatcher::curl ALIAS bugcatcher_curl)
        target_include_directories(bugcatcher_curl PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/curl/include>)
        target_link_libraries(bugcatcher_curl PUBLIC bugcatcher::core CURL::libcurl)
        if(PROJECT_IS_TOP_LEVEL AND NOT MSVC)
            target_compile_options(bugcatcher_curl PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        message(STATUS "bugcatcher: libcurl ${CURL_VERSION_STRING} found, building bugcatcher::curl")
    else()
        message(STATUS "bugcatcher: libcurl not found, bugcatcher::curl is not built")
    endif()
endif()

# --- tests -----------------------------------------------------------------------------------------
if(BUGCATCHER_BUILD_TESTS)
    enable_testing()
    add_executable(bugcatcher_tests
        tests/main.cpp
        tests/JsonEscapeTest.cpp
        tests/ReportEncoderTest.cpp
        tests/ReporterTest.cpp
        tests/TraceSerializerTest.cpp
        tests/Utf8Test.cpp
    )
    target_link_libraries(bugcatcher_tests PRIVATE bugcatcher::core)
    if(NOT MSVC)
        target_compile_options(bugcatcher_tests PRIVATE -Wall -Wextra -Werror)
    endif()
    add_test(NAME bugcatcher_tests COMMAND bugcatcher_tests)
endif()

# --- examples --------------------------------------------------------------------------------------
if(BUGCATCHER_BUILD_EXAMPLES AND TARGET bugcatcher_curl)
    add_executable(bugcatcher_desktop_curl examples/desktop_curl/main.cpp)
    target_link_libraries(bugcatcher_desktop_curl PRIVATE bugcatcher::curl)
endif()
