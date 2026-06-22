CC = g++
CFLAGS = -std=c++17 -Iinclude -O2
SOURCES = src/Lexer.cpp src/ast/AST.cpp src/parser/Parser.cpp \
          src/semantic/SymbolTable.cpp src/semantic/TypeChecker.cpp \
          src/semantic/TypeInference.cpp src/codegen/CodeGenerator.cpp \
          src/codegen/CCodeGenerator.cpp src/vm/VM.cpp src/main.cpp
OUTPUT = hulk

build:
	$(CC) $(CFLAGS) -o $(OUTPUT) $(SOURCES)

clean:
	rm -f $(OUTPUT) output output.c

.PHONY: build clean
