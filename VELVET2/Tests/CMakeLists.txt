cmake_minimum_required(VERSION 3.22)

project(Velvet2DSPTests LANGUAGES CXX)

# Standalone test build: no JUCE, no plugin wrappers, no GUI.
# This lets the audio engine be verified on any machine with a C++17 compiler.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(velvet2_tests
    DSPTests.cpp
    ../Source/DSP/Velvet2Engine.cpp
)

target_include_directories(velvet2_tests PRIVATE ../Source/DSP)

if(MSVC)
    target_compile_options(velvet2_tests PRIVATE /W4 /fp:precise)
else()
    target_compile_options(velvet2_tests PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    target_compile_options(velvet2_tests PRIVATE -ffp-contract=off)
endif()

enable_testing()
add_test(NAME velvet2_dsp COMMAND velvet2_tests)
