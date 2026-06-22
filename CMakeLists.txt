cmake_minimum_required(VERSION 3.16)
project(HULKCompiler VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include_directories(${PROJECT_SOURCE_DIR}/include)

set(SOURCES
    src/Lexer.cpp
    src/ast/AST.cpp
    src/parser/Parser.cpp
    src/semantic/SymbolTable.cpp
    src/semantic/TypeChecker.cpp
    src/semantic/TypeInference.cpp
    src/codegen/CodeGenerator.cpp
    src/codegen/CCodeGenerator.cpp
    src/vm/VM.cpp
    src/main.cpp
)

add_executable(hulk ${SOURCES})

add_executable(lexer_tests src/Lexer.cpp tests/test_lexer.cpp)
add_executable(parser_tests src/Lexer.cpp src/ast/AST.cpp src/parser/Parser.cpp tests/test_parser.cpp)
add_executable(semantic_tests src/Lexer.cpp src/ast/AST.cpp src/parser/Parser.cpp src/semantic/SymbolTable.cpp src/semantic/TypeChecker.cpp src/semantic/TypeInference.cpp tests/test_semantic.cpp)
add_executable(codegen_tests src/Lexer.cpp src/ast/AST.cpp src/parser/Parser.cpp src/codegen/CodeGenerator.cpp tests/test_codegen.cpp)
add_executable(vm_tests src/Lexer.cpp src/ast/AST.cpp src/parser/Parser.cpp src/codegen/CodeGenerator.cpp src/vm/VM.cpp tests/test_vm.cpp)
