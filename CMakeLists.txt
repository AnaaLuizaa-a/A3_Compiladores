cmake_minimum_required(VERSION 3.16)
project(MACSLangCompiler VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Valores são incorporados ao driver macsc e podem ser alterados pelo CLI.
set(MACSLANG_DEFAULT_TARGET "auto" CACHE STRING "Alvo padrão do macsc")
set_property(CACHE MACSLANG_DEFAULT_TARGET PROPERTY STRINGS auto macos-arm64 windows-x86 windows-x64 linux-native)
set(MACSLANG_DEFAULT_TOOLCHAIN "auto" CACHE STRING "Driver C padrão (gnu|msvc)")
set_property(CACHE MACSLANG_DEFAULT_TOOLCHAIN PROPERTY STRINGS auto gnu msvc)
set(MACSLANG_DEFAULT_CC "" CACHE STRING "C compiler do backend; vazio usa padrão da plataforma")

if(NOT MACSLANG_DEFAULT_TARGET MATCHES "^(auto|macos-arm64|windows-x86|windows-x64|linux-native)$")
    message(FATAL_ERROR "MACSLANG_DEFAULT_TARGET inválido: ${MACSLANG_DEFAULT_TARGET}")
endif()
if(NOT MACSLANG_DEFAULT_TOOLCHAIN MATCHES "^(auto|gnu|msvc)$")
    message(FATAL_ERROR "MACSLANG_DEFAULT_TOOLCHAIN inválida: ${MACSLANG_DEFAULT_TOOLCHAIN}")
endif()

add_executable(macsc
    src/main.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/Semantic.cpp
    src/CodeGenerator.cpp
    src/ASTPrinter.cpp
    src/BackendDriver.cpp
    src/BinaryFormat.cpp
    src/Process.cpp
)
target_include_directories(macsc PRIVATE include)
# std::filesystem e o process launcher são compilados para o sistema hospedeiro.
target_compile_definitions(macsc PRIVATE
    MACSLANG_RUNTIME_DIR="${PROJECT_SOURCE_DIR}/runtime"
    MACSLANG_DEFAULT_TARGET="${MACSLANG_DEFAULT_TARGET}"
    MACSLANG_DEFAULT_TOOLCHAIN="${MACSLANG_DEFAULT_TOOLCHAIN}"
    MACSLANG_DEFAULT_CC="${MACSLANG_DEFAULT_CC}")
if(WIN32)
    target_link_libraries(macsc PRIVATE shell32)
endif()
if(MSVC)
    target_compile_options(macsc PRIVATE /W4 /utf-8 /EHsc)
else()
    target_compile_options(macsc PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
find_package(Python3 COMPONENTS Interpreter QUIET)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME macslang_regressao
             COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/test_examples.py"
                     "$<TARGET_FILE:macsc>" "${PROJECT_SOURCE_DIR}")
    if(NOT WIN32)
        add_test(NAME macslang_driver_pe_simulado
                 COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/test_backend_cross_format.py"
                         "$<TARGET_FILE:macsc>" "${PROJECT_SOURCE_DIR}")
    endif()
endif()
