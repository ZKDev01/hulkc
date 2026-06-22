# HULK Compiler

Compilador para el lenguaje HULK que produce un binario nativo a través de generación de código C.

## Build

```bash
make build
```

Compila el proyecto y produce el ejecutable `./hulk` en la raíz del repositorio.

## Ejecución

### Opción 1: C Codegen (default) — Produce binario nativo `./output`

```bash
./hulk programa.hulk
./output
```

1. El compilador analiza el código HULK (lexer → parser → type inference → type checker)
2. Genera `output.c` con un runtime C embebido (valores como `HulkValue` con tagged union, vtables para OOP, helpers para operadores y control de flujo)
3. Compila `output.c` con `gcc -O2 -o output`
4. El resultado es `./output`, un binario standalone sin dependencias más allá de libc

### Opción 2: VM interna (flag `--run`) — Interpreta bytecode

```bash
./hulk --run programa.hulk
```

Usa la máquina virtual original (bytecode Banner interpretado por `VM.cpp`). Sirve como referencia y para depuración.

## Fases del Compilador

```
Código HULK
  → Lexer                     (tokenización)
    → Parser                  (construcción del AST)
      → Type Inference        (inferencia de tipos para variables no anotadas)
        → Type Checker        (validación semántica)
          → C Code Generator  (generación de output.c)
            → gcc -O2         (compilación a binario nativo ./output)
```

Alternativamente, el `Code Generator` puede producir bytecode para la VM interna (usando `--run`).

## Errores

Los errores se reportan a stderr con el formato:

```
(line,col) TYPE: message
```

| Exit code | Tipo      |
|-----------|-----------|
| 1         | Léxico    |
| 2         | Sintáctico|
| 3         | Semántico |

## Estructura del Proyecto

```
hulk-compiler/
├── include/           → Cabeceras (AST, Visitors, codegen)
├── src/               → Implementaciones
│   ├── Lexer.cpp
│   ├── parser/Parser.cpp
│   ├── semantic/      → SymbolTable, TypeChecker, TypeInference
│   ├── codegen/       → CodeGenerator (VM), CCodeGenerator (C)
│   └── vm/VM.cpp
├── tests/             → Casos de prueba HULK
├── Makefile
├── CMakeLists.txt
├── CONTRACT.md
├── REPORT.md
└── README.md
```

## Tests

```bash
# Ejecutar tests vía VM interna
pwsh tests/run-evals.ps1

# Con filtro
pwsh tests/run-evals.ps1 -Filter "minimal|oop|arrays"
```