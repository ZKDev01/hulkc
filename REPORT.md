# Reporte del Compilador HULK

# 1. Introducción

El diseño e implementación de un compilador constituye uno de los ejercicios más completos en Ciencias de la Computación, pues integra conceptos de teoría de lenguajes formales, autómatas, análisis sintáctico, sistemas de tipos, optimización y gestión de memoria. El presente trabajo describe la construcción de un compilador para el lenguaje **HULK** (*Havana University Language for Kompilers*).

HULK es un lenguaje de tipado estático con inferencia de tipos opcional, orientado a objetos con herencia simple, y con la particularidad de que **todo es una expresión**: las construcciones de control (`if`, `while`, `for`), los bloques y las definiciones `let` producen valores y pueden usarse en cualquier contexto donde se espera una expresión. Esta propiedad simplifica la semántica y permite una representación uniforme en el árbol de sintaxis abstracta, lo que facilita tanto el análisis como la generación de código.

El compilador desarrollado consta de cinco fases principales:

1. **Análisis Léxico**: Convierte el código fuente en una secuencia de tokens.
2. **Análisis Sintáctico**: Construye un árbol de sintaxis abstracta (AST) a partir de los tokens.
3. **Análisis Semántico**: Verifica la corrección de tipos, la existencia de símbolos y las reglas de herencia; además infiere tipos donde no hay anotaciones explícitas.
4. **Generación de Código**: Traduce el AST tipado a **BANNER**, una representación intermedia lineal de tres direcciones, o alternativamente a **C**, produciendo ejecutables nativos mediante GCC.
5. **Máquina Virtual**: Ejecuta el código BANNER, gestionando la pila de llamadas, el heap para objetos y el despacho virtual de métodos.

El reporte se organiza siguiendo el flujo de datos del compilador, desde la entrada de texto hasta la ejecución. Cada capítulo aborda una fase o una característica del lenguaje, explicando tanto los fundamentos teóricos como las decisiones de diseño adoptadas.

# 2. Arquitectura General del Compilador

El compilador organiza su trabajo en una sucesión de fases lineales: cada fase toma la representación del programa producida por la anterior, la transforma según su función y entrega una nueva representación a la siguiente. Este diseño clásico, presente en la mayoría de los compiladores, permite separar claramente las responsabilidades y facilita la depuración de cada etapa de forma independiente.

El programa principal orquesta el proceso y admite banderas para detener la compilación en cada fase, lo que resulta útil para inspeccionar las representaciones intermedias.

```
Código fuente (string/archivo)
       │
       ▼
┌──────────────┐
│    Lexer     │ → tokens (vector<Token>)
└──────────────┘
       │
       ▼
┌──────────────┐
│   Parser     │ → AST (ProgramNode)
└──────────────┘
       │
       ▼
┌──────────────┐
│ TypeInference│ → AST con tipos inferidos
└──────────────┘
       │
       ▼
┌──────────────┐
│ TypeChecker  │ → AST verificado semánticamente
└──────────────┘
       │
       ▼
┌──────────────┐
│CodeGenerator │ → Código BANNER (string) / C (output.c)
└──────────────┘
       │
       ▼
┌──────────────┐
│  VM / gcc    │ → Ejecución / salida / ejecutable nativo
└──────────────┘
```

El compilador está escrito en **C++17** y utiliza exclusivamente la biblioteca estándar para el manejo de flujos, contenedores y algoritmos. No se emplean generadores automáticos de lexer/parser (como Flex o Bison); todas las fases se implementan manualmente. Esta decisión proporciona control total sobre la recuperación de errores y permite adaptar el diseño a las necesidades específicas de HULK. Además, el desarrollo manual de cada fase permite profundizar en la teoría subyacente —autómatas, gramáticas, análisis semántico, generación de código—, algo que el simple uso de generadores automáticos no ofrece.

## 2.1. Gestión de Errores

Cada fase implementa su propio mecanismo de reporte de errores:

- **Análisis Léxico**: Cuando se encuentra un carácter o secuencia inválida, no se detiene el análisis inmediatamente. En lugar de eso, se genera un token especial `TOKEN_ERROR` que contiene el lexema problemático y la posición (línea y columna). El lexer continúa escaneando el resto de la entrada y puede producir múltiples tokens de error. Finalmente, el programa principal verifica la presencia de tales tokens y, si los hay, reporta todos y detiene la compilación.

- **Análisis Sintáctico**: Ante un token inesperado, se registra un mensaje de error en un vector interno (`errorMessages`) y se retorna un nodo por defecto para continuar el análisis. No se detiene la compilación ante el primer error, sino que se acumulan todos los errores sintácticos encontrados. Al finalizar el análisis, si hay errores, se reportan todos y la compilación se detiene con código de salida 2.

- **Análisis Semántico**: Se acumulan todos los errores semánticos en un vector sin detenerse ante el primero. Al finalizar el recorrido del AST, si hay errores, se reportan todos y no se procede a la generación de código.

- **Máquina Virtual**: Durante la ejecución, si ocurre un error (división por cero, índice fuera de rango, etc.), se muestra un mensaje y se detiene la ejecución.

# 3. Análisis Léxico

El analizador léxico es la primera fase del compilador y tiene la responsabilidad de transformar una secuencia de caracteres en una secuencia de **tokens** (unidades léxicas con significado sintáctico).

## 3.1. Diseño del Analizador Léxico

El analizador léxico se concibe como un autómata finito determinista (DFA) que recorre el flujo de caracteres de izquierda a derecha, consumiendo la entrada y produciendo una secuencia de tokens. La elección de una implementación manual —frente al uso de generadores automáticos como Lex o Flex— obedece a la necesidad de controlar con precisión la detección y recuperación de errores, así como de integrar el lexer con el resto del compilador sin dependencias externas.

El DFA mantiene internamente los siguientes elementos de estado:
- Un puntero de lectura sobre la cadena de entrada.
- El carácter actual bajo análisis.
- Las coordenadas de línea y columna del carácter actual, para el posterior reporte de errores.
- Una tabla de palabras reservadas que se construye estáticamente a partir de la definición del lenguaje.

El lexer opera bajo demanda: cada vez que el analizador sintáctico solicita un nuevo token, el DFA se ejecuta desde su estado actual hasta reconocer un token o detectar un error. Al terminar, actualiza su estado interno (posición, línea, columna) y devuelve el token reconocido.

## 3.2. Proceso de Tokenización

El proceso de reconocimiento de un token se modela como un DFA con un estado inicial y varios estados de aceptación, cada uno correspondiente a una categoría léxica:

1. **Estado inicial**: se descartan todos los caracteres considerados "blancos" (espacios, tabuladores, saltos de línea) así como los comentarios. Para los comentarios de línea (`//`), se consume hasta el siguiente salto de línea; para los de bloque (`/* */`), se consume hasta encontrar el cierre `*/`, sin permitir anidamiento. Este bucle de descarte continúa hasta que se encuentra un carácter no blanco ni inicio de comentario.

2. Si se alcanza el final de la entrada, el DFA transita a un estado final que produce el token de fin de archivo.

3. Una vez que se tiene un carácter significativo, el DFA realiza una transición condicional según la clase del carácter:
   - **Letras o guion bajo**: se ingresa a un sub-autómata que consume la secuencia completa de caracteres que cumplen el patrón `[a-zA-Z_][a-zA-Z0-9_]*` (identificadores). Al finalizar la lectura, se consulta la tabla de palabras reservadas: si la cadena coincide con alguna palabra clave, se produce un token de tipo `KEYWORD`; en caso contrario, se produce un token `IDENTIFIER`.
   - **Dígitos**: se ingresa a un sub-autómata que consume dígitos y, opcionalmente, un único punto decimal. Si después de consumir la parte numérica se encuentra una letra, se genera un token de error léxico. En caso de éxito, se produce un token `NUMBER`.
   - **Comilla doble**: se ingresa a un sub-autómata que consume caracteres hasta encontrar la comilla de cierre, respetando las secuencias de escape (`\"`, `\n`, `\t`, `\\`). Si se alcanza el final de la entrada sin cerrar la comilla, se genera un token de error. En caso contrario, se produce un token `STRING`.
   - **Otros caracteres**: se ingresa a un sub-autómata de operadores y signos de puntuación. Este examina el carácter actual y, utilizando un carácter de anticipación, decide si forma parte de un operador de dos caracteres (por ejemplo, `:=`, `==`, `<=`, `@@`). Si la combinación es válida, se consumen ambos caracteres y se produce el token correspondiente; en caso contrario, se consume un solo carácter y se produce el token del operador simple.

Cada token generado, independientemente de su tipo, lleva consigo:
- El **lexema** (la subcadena de entrada que lo originó).
- El **tipo de token** (categoría gramatical).
- La **línea y columna** de inicio en el texto fuente, lo que permite a las fases posteriores emitir mensajes de error con localización precisa.

## 3.3. La Regla del Token Más Largo Posible

El comportamiento descrito para los operadores —utilizar un carácter de anticipación para decidir si formar un operador de dos caracteres o uno de un solo carácter— responde a un principio fundamental en el diseño de analizadores léxicos: la **regla de la máxima munch** (o *token más largo posible*). Esta regla establece que, ante una ambigüedad, el lexer debe consumir la secuencia de caracteres más larga que constituya un token válido según la especificación del lenguaje.

La aplicación de esta regla evita interpretaciones erróneas y garantiza que la división en tokens sea determinista. Por ejemplo, en la entrada `a<=1`, el lexer, al encontrar el carácter `<`, inspecciona el siguiente carácter y ve que es `=`. La cadena `<=` está definida en el lenguaje como operador de dos caracteres (menor o igual). Siguiendo la regla de la máxima munch, el lexer consume ambos caracteres y produce un único token `LE`. En contraste, en la entrada `a<1`, el siguiente carácter después de `<` es `1`, que no forma un operador de dos caracteres, por lo que se produce un token `<` por separado.

El uso sistemático de esta regla garantiza que el análisis léxico sea coherente con la gramática definida para HULK.

## 3.4. Palabras Reservadas

HULK define las siguientes palabras clave, que el lexer reconoce y tokeniza adecuadamente:

| Palabra clave | Token asociado | Palabra clave | Token asociado |
| ------------- | -------------- | ------------- | -------------- |
| `let`         | `KW_LET`       | `function`    | `KW_FUNCTION`  |
| `in`          | `KW_IN`        | `type`        | `KW_TYPE`      |
| `if`          | `KW_IF`        | `inherits`    | `KW_INHERITS`  |
| `else`        | `KW_ELSE`      | `new`         | `KW_NEW`       |
| `elif`        | `KW_ELIF`      | `self`        | `KW_SELF`      |
| `while`       | `KW_WHILE`     | `base`        | `KW_BASE`      |
| `for`         | `KW_FOR`       | `true`        | `KW_TRUE`      |
| `is`          | `KW_IS`        | `false`       | `KW_FALSE`     |
| `as`          | `KW_AS`        | `null`        | `KW_NULL`      |

# 4. Análisis Sintáctico

El analizador sintáctico es la segunda fase del compilador. Su función es tomar la secuencia de tokens producida por el lexer y determinar si dicha secuencia constituye una frase válida según la gramática del lenguaje HULK. Como resultado, el parser construye una representación jerárquica del programa llamada **Árbol de Sintaxis Abstracta (AST)**. Este árbol captura la estructura del programa de forma que sea fácilmente procesable por las fases posteriores.

## 4.1. Diseño del Analizador Sintáctico

El parser de HULK se implementa como un **analizador descendente recursivo predictivo**, que pertenece a la familia de los parsers **LL(1)**. Para comprender su diseño, es necesario analizar la gramática original de HULK, transformarla en una gramática LL(1) equivalente, y mostrar cómo la implementación manual codifica esa gramática.

### 4.1.1. Gramática Original y Transformación

La gramática original para las expresiones presenta recursión izquierda y ambigüedad debido a la falta de definición de precedencia y asociatividad. Para obtener una gramática equivalente que sea LL(1), se aplican dos transformaciones estándar:

1. **Eliminación de la recursión por la izquierda**.
2. **Factorización por la izquierda** (cuando sea necesario).

Además, se incorpora la **precedencia y asociatividad** mediante la introducción de niveles jerárquicos de no terminales. El resultado es una gramática no ambigua y LL(1). A continuación se muestra la gramática transformada para las expresiones aritméticas y lógicas:

```
Expr                → LogicalOr
LogicalOr           → LogicalAnd LogicalOrRest
LogicalOrRest       → '|' LogicalAnd LogicalOrRest | ε
LogicalAnd          → Equality LogicalAndRest
LogicalAndRest      → '&' Equality LogicalAndRest | ε
Equality            → Relational EqualityRest
EqualityRest        → ('==' | '!=') Relational EqualityRest | ε
Relational          → Additive RelationalRest
RelationalRest      → ('<' | '>' | '<=' | '>=') Additive RelationalRest | ε
Additive            → Multiplicative AdditiveRest
AdditiveRest        → ('+' | '-') Multiplicative AdditiveRest | ε
Multiplicative      → Power MultiplicativeRest
MultiplicativeRest  → ('*' | '/' | '%' | '@' | '@@') Power MultiplicativeRest | ε
Power               → Unary PowerRest
PowerRest           → '^' Unary PowerRest | ε
Unary               → ('!' | '-') Unary | Primary
Primary             → NUMERO | STRING | KW_TRUE | KW_FALSE | KW_NULL
                    | IDENTIFICADOR | '(' Expr ')' | ...
```

Esta gramática ya no tiene recursión izquierda: los operadores se manejan mediante repeticiones a la derecha, lo que en la práctica se implementa con bucles en lugar de recursión. La asociatividad se controla mediante la forma de agrupar: los operadores asociativos a la izquierda se implementan con bucles que construyen árboles hacia la izquierda; la potenciación (`^`) se trata especialmente para conseguir asociatividad derecha.

### 4.1.2. Verificación de la Condición LL(1)

Para comprobar que la gramática transformada es LL(1), es necesario calcular los conjuntos **First** y **Follow** de los no terminales y verificar que para cada no terminal y para cada par de producciones se cumple que los conjuntos de predicción son disjuntos.

El cálculo muestra que para cada nivel de precedencia, la decisión entre continuar con un operador o pasar al siguiente nivel se basa únicamente en el token actual. Por ejemplo, `LogicalOrRest` tiene dos producciones: una que consume `'|'` y otra que es `ε`. La primera tiene como predicción `{'|'}`, mientras que la segunda tiene como predicción `Follow(LogicalOrRest)`, que no contiene `'|'`. Por tanto, son disjuntos.

Lo mismo ocurre para cada nivel de operadores. La gramática es, por tanto, **LL(1)**.

### 4.1.3. Implementación sin Tabla Explícita

Un parser LL(1) clásico se construye a partir de una tabla de análisis predictivo y una pila. Sin embargo, en la práctica muchos compiladores reales no construyen la tabla explícitamente, sino que codifican su información directamente en la estructura de funciones recursivas. Esto es posible porque la gramática LL(1) garantiza que, en cada punto, el token actual determina de forma única qué producción aplicar.

De manera análoga, cada nivel de precedencia se implementa con una función que llama a la siguiente y luego procesa un bucle de operadores de ese nivel. La tabla de precedencia (niveles y asociatividad) se codifica en el orden de llamada y en la lógica de los bucles. Esto es equivalente a tener una tabla, pero más legible y fácil de modificar.

## 4.2. Algoritmo de Pratt (Precedence Climbing)

El algoritmo de Pratt (o *precedence climbing*) es una técnica de análisis descendente para expresiones con operadores binarios que permite manejar la precedencia y asociatividad de forma elegante y eficiente. Aunque no sigue explícitamente la gramática LL(1) transformada, produce los mismos árboles sintácticos.

### 4.2.1. Niveles de Precedencia en HULK

HULK define los siguientes niveles de precedencia (de menor a mayor):

| Nivel | Operadores               | Descripción                                     | Asociatividad |
| ----- | ------------------------ | ----------------------------------------------- | ------------- |
| 2     | `&`                      | AND lógico                                      | Izquierda     |
| 3     | `==`, `!=`               | Igualdad                                        | Izquierda     |
| 4     | `<`, `>`, `<=`, `>=`     | Relacionales                                    | Izquierda     |
| 5     | `+`, `-`                 | Suma y resta                                    | Izquierda     |
| 6     | `*`, `/`, `%`, `@`, `@@` | Multiplicación, división, módulo, concatenación | Izquierda     |
| 7     | `^`                      | Potenciación                                    | Derecha       |

También se encuentra el operador OR lógico (`|`), con un nivel de precedencia 1 y asociatividad izquierda. La potenciación es asociativa a la derecha para seguir la convención matemática: `2 ^ 3 ^ 2` se interpreta como `2 ^ (3 ^ 2) = 512`. El resto son asociativos a la izquierda.

### 4.2.2. Funcionamiento del Algoritmo

El algoritmo se implementa mediante una función recursiva `parseBinaryOp(minPrecedence)` que:

1. Parsea el operando izquierdo llamando a `parseUnary()` (que maneja literales, variables, paréntesis, llamadas, etc.).
2. Mientras el siguiente token sea un operador binario con precedencia mayor o igual que `minPrecedence`:
   1. Consume el operador.
   2. Calcula la próxima precedencia mínima para el operando derecho:
      - Si el operador es asociativo a la izquierda, `nextPrec = prec + 1`.
      - Si es asociativo a la derecha (como `^`), `nextPrec = prec`.
   3. Parsea el operando derecho con `parseBinaryOp(nextPrec)`.
   4. Construye un nodo binario con el operador y los operandos izquierdo y derecho; el nuevo izquierdo pasa a ser este nodo.
3. Retorna el árbol construido.

Este algoritmo es lineal en el número de operadores y utiliza solo un token de lookahead.

## 4.3. Construcciones Estructurales

El parser reconoce todas las construcciones del lenguaje HULK:

- **Literales**: números, cadenas, booleanos, `null`.
- **Variables**: identificadores simples, además de `self` y `base` (tratadas como variables especiales).
- **Expresiones entre paréntesis**: `(expr)`.
- **Llamadas a función**: `identificador(argumentos)`.
- **Creación de objetos**: `new NombreTipo(argumentos)`.
- **Vectores**: literales `[e1, e2, ...]` y comprensiones `[expr | var in iterable]`.
- **Bloques**: `{ expr1; expr2; ... }` como expresiones.
- **`let`**: `let var1 = expr1, var2 = expr2 in cuerpo`.
- **`if`**: `if (cond) then_expr elif (cond2) elif_expr else else_expr`.
- **`while`**: `while (cond) cuerpo`.
- **`for`**: `for (var in iterable) cuerpo`.
- **Funciones**: `function nombre(parametros) : TipoRetorno => expr`.
- **Tipos**: `type Nombre(arg1, arg2) inherits Padre { ... }`.
- **Asignación destructiva**: `:=` sobre variables, atributos y elementos de vector.
- **Arreglos**: literales `{e1, e2, e3}` y creación con tamaño `new Type[size]`.

## 4.4. Manejo de Errores Sintácticos

El parser implementa una política de detección temprana de errores con reporte inmediato. Cuando se encuentra un token inesperado, se genera un mensaje de error que incluye la línea, columna y el token problemático.

**Estrategias concretas**:
- **Uso de `expect()`**: para tokens obligatorios (por ejemplo, `(` después de `if`). Si no se encuentra el token esperado, se reporta un error y se continúa consumiendo tokens hasta un punto de sincronización para evitar una cascada de errores.
- **Nodos de respaldo**: cuando ocurre un error en medio de una construcción, el parser retorna un nodo por defecto para no detener por completo el análisis.
- **Acumulación sin excepciones**: el parser registra el error en un vector y prosigue. Al final del análisis, si hay errores, el programa principal los muestra y la compilación se detiene antes de pasar a la siguiente fase.

# 5. Representación Intermedia del Programa (AST)

El AST (Árbol de Sintaxis Abstracta) es la estructura de datos central que el compilador construye a partir de la secuencia de tokens proporcionada por el parser. Cada nodo del AST representa una construcción del lenguaje, omitiendo detalles sintácticos irrelevantes como paréntesis, punto y coma o espacios en blanco.

## 5.1. Jerarquía de Nodos

Los nodos del AST se organizan en categorías según su función:

**Expresiones atómicas**:
- `NumberLiteralNode`, `StringLiteralNode`, `BoolLiteralNode`, `NullLiteralNode`: literales del lenguaje.
- `VariableNode`: referencia a una variable, a `self` o a `base`.
- `VectorLiteralNode`: creación de un vector.

**Expresiones compuestas**:
- `BinaryOpNode`: operación binaria.
- `UnaryOpNode`: operación unaria.
- `FunctionCallNode`: invocación de una función global.
- `MethodCallNode`: invocación de un método sobre un objeto.
- `IndexAccessNode`, `IndexAssignNode`: acceso y asignación por índice en vectores.
- `LetNode`, `IfNode`, `WhileNode`, `ForNode`, `BlockNode`.
- `AssignmentNode`: asignación destructiva (`:=`).
- `PrintNode`: llamada a la función incorporada `print`.
- `NewNode`: creación de una instancia de un tipo definido por el usuario.
- `NewArrayNode`: creación de un arreglo con tamaño.
- `IsNode`, `AsNode`: verificación de tipo dinámico y downcasting.
- `AttributeAccessNode`, `AttributeAssignNode`: acceso y asignación de atributos.

**Definiciones** (solo en la raíz del programa):
- `FunctionDefNode`: definición de una función global.
- `TypeDefNode`: definición de un tipo.
- `ProgramNode`: nodo raíz que contiene todas las definiciones y la expresión global.

## 5.2. El Patrón Visitor

Para recorrer el AST y realizar las distintas fases del compilador, se utiliza el patrón de diseño **Visitor**. Este patrón separa la estructura del AST de los algoritmos que operan sobre ella, permitiendo añadir nuevas funcionalidades sin modificar las clases de los nodos.

La clase abstracta `ASTVisitor` declara un método `visit` virtual para cada tipo de nodo. Cada nodo concreto implementa un método `accept(ASTVisitor&)` que invoca al `visit` correspondiente. De esta forma, el recorrido del AST se inicia llamando a `accept` sobre el nodo raíz, y este delega la operación al visitor que corresponda.

# 6. Análisis Semántico

El análisis semántico es responsable de verificar que el programa sea bien tipado y que todos los identificadores estén definidos en sus ámbitos. Se implementa en dos pasos: primero la **inferencia de tipos** y luego la **verificación de tipos** propiamente dicha.

## 6.1. Tabla de Símbolos

La tabla de símbolos maneja los ámbitos anidados. Cada ámbito es un mapa de nombre de variable a información de tipo y posición. Las operaciones principales permiten entrar y salir de ámbitos, declarar variables y funciones, y realizar búsquedas desde el ámbito actual hacia arriba. La tabla también almacena el tipo actual (en métodos) y el nombre del tipo actual, necesarios para verificar accesos a atributos y llamadas a `base`.

## 6.2. Registro de Tipos

El registro de tipos mantiene información sobre todos los tipos conocidos (built-in y definidos por el usuario). Para cada tipo se almacena:
- Nombre del tipo.
- Nombre del tipo del que hereda.
- Lista de tipos de los argumentos del constructor.
- Lista de atributos.
- Lista de métodos.

La información almacenada se utiliza para verificar la relación de subtipado (recorriendo la cadena de herencia), calcular el ancestro común más bajo (útil para inferir el tipo de un `if` o de un vector), y buscar métodos y atributos en la jerarquía.

Los tipos built-in (`Object`, `Number`, `String`, `Bool`) se registran en el constructor. El tipo `Vector` se registra como un tipo built-in con los métodos `size()` y `append()`.

## 6.3. Inferencia de Tipos

La inferencia de tipos corre antes que la verificación de tipos y asigna tipos a los símbolos que no tienen anotaciones explícitas. La **razón de ser de esta separación** es que HULK permite anotaciones de tipo opcionales. Para poder verificar la corrección de tipos de un programa, el compilador necesita conocer el tipo de todas las expresiones y símbolos. Sin embargo, muchos símbolos no tienen anotaciones explícitas. Por tanto, es necesario un primer paso que **deduzca** los tipos faltantes a partir del contexto. Una vez que todos los símbolos tienen un tipo asignado, el verificador de tipos puede aplicar las reglas semánticas de forma directa y precisa.

### 6.3.1. Estrategia de Inferencia

La inferencia sigue un enfoque de **recolección de usos** de abajo hacia arriba:

1. **Inferir tipos de expresiones**: Las expresiones atómicas tienen tipos conocidos. Las expresiones compuestas propagan tipos según reglas estándar. Por ejemplo, `a + b` infiere `Number` independientemente de `a` y `b`.

2. **Inferir tipos de variables `let`**: Si una variable no tiene anotación, su tipo se toma del tipo inferido de su expresión de inicialización.

3. **Inferir tipos de parámetros de función**: El algoritmo recorre el cuerpo de la función y recolecta todas las operaciones realizadas con cada parámetro. Por ejemplo, si un parámetro `x` aparece en `x + 1`, se deduce que `x` debe ser `Number`. Si aparece en `x @ "hello"`, se deduce que `x` debe ser `String`.

   Cuando un parámetro se usa en un método (`x.foo()`), el algoritmo busca entre todos los tipos concretos conocidos aquel que tenga un método con ese nombre. Si exactamente un tipo coincide, se infiere ese tipo. Si hay varios o ninguno, la inferencia falla y se requiere anotación explícita.

   Si hay usos conflictivos (ej. `x + 1` y `x @ "a"`), la inferencia falla porque no hay un tipo único que satisfaga ambos usos.

4. **Inferir tipo de retorno de función**: Se infiere del tipo del cuerpo. Si el cuerpo es un bloque, se toma el tipo de la última expresión.

## 6.4. Verificación de Tipos

El verificador de tipos recorre el AST después de la inferencia y verifica cada nodo según las reglas semánticas de HULK.

### 6.4.1. Reglas Principales

**Expresiones aritméticas** (`+`, `-`, `*`, `/`, `%`, `^`): Ambos operandos deben ser `Number`; el resultado es `Number`.

**Expresiones relacionales** (`<`, `>`, `<=`, `>=`): Ambos operandos `Number`; resultado `Bool`.

**Expresiones de igualdad** (`==`, `!=`): Se permite comparar `null` con cualquier tipo de usuario, y se permite comparar primitivos del mismo tipo (`Number`, `String`, `Bool`). No se permite comparar dos tipos de usuario entre sí para evitar ambigüedades sobre la definición de igualdad. El resultado es `Bool`.

**Expresiones lógicas** (`&`, `|`): Ambos operandos `Bool`; resultado `Bool`.

**Concatenación de strings** (`@`, `@@`): Ambos operandos deben ser `String`, `Number` o `Boolean` (se convierten automáticamente en tiempo de ejecución). El resultado es `String`.

**Operador unario `!`**: Operando `Bool`, resultado `Bool`.

**Operador unario `-`**: Operando `Number`, resultado `Number`.

**Expresión `let`**: Para cada variable, se verifica que el tipo de la expresión de inicialización sea subtipo del tipo anotado (si lo hay). Se declara la variable en un nuevo ámbito antes de procesar las siguientes variables (permitiendo referencias a variables anteriores). El cuerpo se procesa en el mismo ámbito.

**Expresión `if`**: La condición debe ser `Bool`. Se procesan las ramas `then` y `else`; el tipo resultante es el LCA de ambas ramas. El parser siempre genera un `else` explícito, por lo que el verificador siempre procesa ambas ramas.

**Ciclo `while`**: La condición debe ser `Bool`. El cuerpo se procesa; su tipo se ignora.

**Ciclo `for`**: El verificador reconoce dos casos concretos para el iterable:
- Si es una llamada a `range(inicio, fin)`, se permite y la variable de iteración se tipa como `Number`.
- Si es un `Vector[T]`, se permite y la variable de iteración se tipa como `T`.
- Para cualquier otro iterable, se produce un error semántico.

**Funciones**: Se verifica que los parámetros no tengan nombres duplicados. Los tipos de los parámetros se toman de las anotaciones o de la inferencia. El tipo de retorno anotado (si existe) debe ser supertipo del tipo inferido del cuerpo.

**Definiciones de tipo**: En una primera pasada se registran todos los nombres de tipo. En una segunda pasada se propaga la herencia y se verifica que no haya ciclos. En una tercera pasada se verifican atributos y métodos:
- Los atributos son privados al tipo que los define, pero accesibles desde cualquier subtipo.
- Los métodos son públicos y virtuales.
- Un método que sobrescribe debe tener exactamente la misma firma.
- `base` solo puede usarse dentro de métodos y debe referirse a un método existente en el padre.

**Creación de objetos (`new`)**: Se verifica que el tipo exista. El número y tipos de los argumentos deben coincidir con los parámetros del tipo. Si el tipo tiene padre, los argumentos del padre se pasan implícitamente.

**Acceso a atributos**: Se verifica que el atributo exista en el tipo del objeto. El acceso está permitido si el tipo actual es subtipo del tipo que posee el atributo.

**Llamada a método**: Se verifica que el método exista en el tipo del objeto. Los argumentos deben coincidir en número y tipo.

**Operadores `is` / `as`**: `is` verifica que los tipos sean comparables; el resultado es `Bool`. `as` realiza un downcast; la expresión resultante tiene el tipo al que se hace cast.

### 6.4.2. Relación de Subtipado

La relación de subtipado `T1 ≤ T2` se define como:
- `T1 = T2`
- `T1` hereda de `T2` (directa o indirectamente)
- `T2 = Object` (siempre es cierto)
- Para tipos built-in: `Number`, `String`, `Bool` solo son subtipos de sí mismos y de `Object`.

Esta relación es transitiva y reflexiva, pero no simétrica.

### 6.4.3. LCA (Ancestro Común Más Bajo)

El LCA es importante para el `if` y para la inferencia de vectores. Se calcula recorriendo las cadenas de parentesco desde cada tipo hasta la raíz y encontrando el primer ancestro común. Por ejemplo, el LCA de `Circle` y `Square` (ambos heredando de `Shape`) es `Shape`; el LCA de `Number` y `String` es `Object`.

# 7. Generación de Código

El generador de código traduce el AST tipado a una representación ejecutable. Se han implementado dos backends: uno que genera código para la máquina virtual BANNER, y otro que genera código C para producir ejecutables nativos mediante GCC.

## 7.1. Generación de Código BANNER

BANNER es una representación intermedia lineal de tres direcciones diseñada específicamente para el compilador HULK. Un programa BANNER consta de tres secciones:

- **Sección `.TYPES`**: Describe la estructura de los tipos definidos por el usuario: atributos (en orden, incluyendo heredados) y la tabla virtual que mapea nombres de métodos a etiquetas de función.
- **Sección `.DATA`**: Pool de strings constantes; cada string recibe una etiqueta y puede ser cargada con `LOAD`.
- **Sección `.CODE`**: Contiene las funciones. Cada función declara sus parámetros formales y variables locales.

### 7.1.1. Construcción de Metadatos de Tipos

Antes de generar el código para las funciones, el generador construye los metadatos de tipos. Este proceso:

1. Ordena los tipos topológicamente (padres antes que hijos) para garantizar que cuando se procesa un tipo, su padre ya esté disponible.
2. Para cada tipo, copia los atributos del padre y añade los propios.
3. Copia la tabla virtual del padre y sobrescribe las entradas de los métodos sobrescritos. Los métodos nuevos se añaden al final.

La convención de nombres para las funciones de método es `__type_NombreTipo_nombreMetodo`.

### 7.1.2. Generación de Instrucciones

Cada nodo del AST tiene un método `visit` en el generador de código que emite una o más instrucciones BANNER. El generador mantiene contadores para temporales y etiquetas, el código acumulado, y el resultado de la última expresión.

**Literales**: Los números generan `t = valor`; los strings se agregan al pool y luego `t = LOAD sX`; los booleanos generan `t = 1` o `t = 0`; `null` genera `t = 0`.

**Expresiones binarias**: Las aritméticas generan `t2 = t0 + t1`; las relacionales generan comparaciones; las lógicas generan `t2 = t0 & t1` o `t2 = t0 | t1`; la concatenación usa el mismo opcode que el AND lógico, y la VM discrimina en tiempo de ejecución según los tipos de los operandos.

**Variables**: Si el nombre es un atributo del tipo actual, se genera `t = GETATTR self attrName`. En otro caso, se usa el nombre directamente como variable local.

**Let**: Para cada variable, se evalúa su inicializador. Si la variable ya existe en el ámbito (shadowing), se guarda su valor actual en un temporal antes de asignar el nuevo. Se procesa el cuerpo y, al salir, se restauran las variables salvadas.

**If**: Se genera código con etiquetas `Lthen`, `Lelse` y `Lend`, asignando el resultado de la rama correspondiente.

**While**: Se genera con etiquetas `Lstart`, `Lbody` y `Lend`, con la condición evaluada al inicio de cada iteración.

**For**: Se reconocen dos casos:
- Si el iterable es `range(inicio, fin)`, se genera código inline con un contador.
- Si el iterable es un `Vector`, se emiten llamadas a las funciones built-in `vector_next` y `vector_current`.

**Función call**: Se emiten instrucciones `PARAM` para cada argumento, luego `t = CALL nombreFuncion`.

**Método call**: Si el objeto es `base`, se emite `CALL __type_Padre_metodo` (llamada directa). En otro caso: `PARAM obj`, luego `PARAM` para cada argumento, luego `t = VCALL obj metodo`.

**New**: Se genera `t_obj = ALLOCATE Tipo` y luego `SETATTR` para cada atributo.

**Arreglos**: Para `new Type[size]`, se evalúa el tamaño y se crea el vector con `vector_init`. Si hay inicializador, se evalúa para cada slot mediante un bucle.

### 7.1.3. Manejo de Shadowing y Ámbitos

El generador mantiene el conjunto de variables declaradas en el ámbito actual y una pila de variables salvadas para restaurar al salir. Cuando un `let` redeclara una variable ya existente, se emite código que guarda el valor original en un temporal, asigna el nuevo valor, ejecuta el cuerpo, y restaura el valor original.

## 7.2. Generación de Código C

Como alternativa al backend BANNER, se implementó un backend de generación de código C que produce ejecutables nativos mediante GCC.

### 7.2.1. Representación de Valores

Todos los valores HULK comparten una única estructura C:

```c
typedef struct {
    int type;
    double num;
    char* str;
    int boolean;
    void* obj;
} HulkValue;
```

El campo `type` indica el tipo de valor: `HULK_NUM`, `HULK_STR`, `HULK_BOOL`, `HULK_OBJ`, `HULK_NUL`, o `HULK_VEC`. Dependiendo del tipo, se utilizan diferentes campos.

### 7.2.2. Runtime Embebido

El runtime se embebe como un literal de cadena C dentro del generador, proporcionando funciones para:
- Constructores: `hulk_num`, `hulk_str`, `hulk_bool`, `hulk_nul`, `hulk_obj`.
- Operadores aritméticos: `hulk_add`, `hulk_sub`, `hulk_mul`, `hulk_div`, `hulk_pow`, `hulk_mod`, `hulk_neg`.
- Comparaciones: `hulk_eq`, `hulk_neq`, `hulk_lt`, `hulk_gt`, `hulk_le`, `hulk_ge`, `hulk_truthy`.
- Operadores lógicos: `hulk_and`, `hulk_or`, `hulk_not`.
- Operaciones con vectores: `hulk_vec_new`, `hulk_vec_push`, `hulk_vec_get`, `hulk_vec_set`, `hulk_vec_len`.
- Sistema de objetos: `hulk_alloc`, `hulk_getattr`, `hulk_setattr`, `hulk_is_type`.
- Funciones matemáticas: `func_sin`, `func_cos`, `func_tan`, `func_sqrt`, `func_exp`, `func_log`, `func_rand`.

### 7.2.3. Sistema de Objetos

Los objetos se implementan mediante:
1. **Arreglos planos de atributos**: Cada objeto es un `HulkObject` seguido de sus valores de atributos. La disposición de atributos se calcula recorriendo la cadena de herencia completa, asegurando índices consistentes.
2. **Tablas virtuales**: Cada tipo tiene una tabla virtual con punteros a funciones para todos los métodos. Los métodos no sobrescritos apuntan a la implementación del ancestro más cercano.
3. **Constructores**: Cada tipo tiene un `_new` que asigna el objeto con el número correcto de atributos y los inicializa.

### 7.2.4. Estrategia de Generación

El generador utiliza tres buffers:
1. **Cabecera**: Contiene el runtime embebido y declaraciones forward de funciones.
2. **Cuerpo**: Contiene los cuerpos de funciones y métodos compilados.
3. **Pie**: Contiene la función `main()` con inicialización de tipos y el cuerpo del programa.

Cada expresión genera variables temporales en estilo SSA. Los nodos `let`, bloques y bucles usan ámbitos C (`{ ... }`). Los `if` se compilan a `if (hulk_truthy(...)) { ... } else { ... }`; los `while` usan `goto` para evitar doble evaluación de la condición.

### 7.2.5. Pipeline de Compilación

El pipeline completo para el backend C es:

```
Código fuente (.hulk) → Lexer → Parser → TypeInference → TypeChecker → CCodeGenerator (output.c) → gcc -O2 (./output)
```

# 8. La Máquina Virtual BANNER

La máquina virtual ejecuta el código BANNER generado. Está diseñada para ser simple pero completa, soportando números de punto flotante, strings, objetos en heap con atributos y métodos virtuales, y vectores como estructuras especiales.

## 8.1. Estructuras de Datos

**HeapObject**: Representa un objeto asignado dinámicamente, con arreglos paralelos para almacenar números, strings y handles (referencias a otros objetos). Esta separación es necesaria porque la VM trata todos los valores como `double` en las operaciones aritméticas, pero para strings y handles necesita metadatos adicionales.

**VectorObject**: Estructura especial para vectores, con arreglos paralelos para números, strings, handles y booleanos, además de un índice de iteración.

**Frame**: Representa un marco de pila durante la ejecución, con mapas para variables locales según su tipo, y arreglos para parámetros.

## 8.2. Ciclo de Ejecución

La ejecución comienza con un frame para la función `entry`. Luego itera sobre las instrucciones del código actual, actualizando el contador de programa y ejecutando cada instrucción. Para evitar bucles infinitos, se establece un límite de pasos totales.

## 8.3. Instrucciones Principales

**Operaciones aritméticas**: Obtienen los valores numéricos de los operandos, realizan la operación y almacenan el resultado.

**Comparaciones**: Similar a las aritméticas, pero producen 1 (verdadero) o 0 (falso).

**AND_OP**: Instrucción de doble propósito. Si al menos uno de los operandos es string, realiza concatenación de strings (conversión automática del otro operando). Si ambos son números, realiza AND lógico.

**LOAD**: Carga un string desde el pool de datos.

**PARAM**: Acumula argumentos para la siguiente llamada a función.

**CALL**: Construye un nuevo frame, copia los parámetros acumulados y transfiere el control a la función. Soporta funciones built-in (implementadas en C++) y definidas por el usuario.

**VCALL**: Similar a `CALL`, pero realiza despacho virtual. Busca el tipo del objeto, su tabla virtual, resuelve el método y llama a la función correspondiente, pasando el objeto como primer argumento (`self`).

**ALLOCATE**: Crea un nuevo objeto en heap con el número correcto de atributos.

**GETATTR / SETATTR**: Acceden a atributos por nombre, buscando el índice en la descripción del tipo y almacenando/recuperando del arreglo apropiado.

**IS_OP / AS_OP**: Implementan `x is Tipo` y `x as Tipo`, recorriendo la cadena de herencia desde el tipo real del objeto.

**RETURN**: Recupera el valor de retorno, restaura el frame anterior y continúa la ejecución.

**PRINT**: Imprime el valor de una variable, detectando automáticamente si es número, string o handle.

# 9. Vectores en HULK

Los vectores son una adición importante al lenguaje HULK, proporcionando una colección homogénea de elementos de tamaño variable. La implementación de vectores requirió modificaciones en todas las fases del compilador.

## 9.1. Sintaxis de Vectores

**Literal de vector**:

```hulk
[1, 2, 3]           // vector de números
["a", "b", "c"]     // vector de strings
[]                  // vector vacío (tipo inferido Vector<Object>)
```

**Comprensión de vectores** (list comprehension):

```hulk
[x * 2 | x in range(0, 10)]   // genera [0, 2, 4, ..., 18]
[x | x in [1,2,3]]            // copia del vector
```

**Acceso y asignación por índice**:

```hulk
v[0]            // lectura
v[0] := 99      // escritura
```

**Métodos**:

```hulk
v.size()        // retorna el número de elementos
v.append(x)     // agrega x al final
```

**Iteración**:

```hulk
for (x in v) print(x);
```

## 9.2. Representación en el AST

Se añadieron tres nuevos nodos:
- `VectorLiteralNode`: contiene la lista de elementos o, si es comprensión, la expresión, variable e iterable.
- `IndexAccessNode`: contiene la expresión de vector y el índice.
- `IndexAssignNode`: similar a `IndexAccessNode` pero con un valor para asignar.

## 9.3. Inferencia de Tipos para Vectores

El tipo de un vector es **paramétrico**: `Vector[T]`, donde `T` es el tipo de los elementos. El inferidor calcula `T` como el LCA de los tipos de todos los elementos. Para un vector vacío, `T = Object`. Para una comprensión, `T` es el tipo de la expresión de comprensión.

**Ejemplos**:
- `[1,2,3]` → `Vector[Number]`
- `["a","b"]` → `Vector[String]`
- `[1,"a"]` → `Vector[Object]`
- `[]` → `Vector[Object]`

## 9.4. Verificación de Tipos para Vectores

- **IndexAccessNode**: Se verifica que el objeto sea de tipo `Vector[T]` y que el índice sea `Number`. El tipo resultante es `T`.
- **IndexAssignNode**: Similar, pero además se verifica que el valor sea subtipo de `T`.
- **Método `size`**: Verifica que el objeto sea `Vector[T]`; retorna `Number`.
- **Método `append`**: Verifica que el objeto sea `Vector[T]` y que el argumento sea subtipo de `T`; retorna `Number`.

## 9.5. Generación de Código para Vectores

**Literal vacío**: `t = VNEW` (instrucción especial de la VM).

**Literal con elementos**: Después de `VNEW`, se emite una secuencia de `VCALL append` para cada elemento.

**Acceso por índice**: `t2 = CALL vector_get t0 t1` (función built-in).

**Asignación por índice**: `CALL vector_set t0 t1 t2`.

**Comprensión**: Se genera un bucle que itera sobre el iterable, calcula la expresión en cada iteración, y hace `append` al vector nuevo.

## 9.6. Arreglos como Azúcar Sintáctico

Además de la sintaxis con corchetes, HULK soporta arreglos mediante:
- **Array literal `{...}`**: La sintaxis `{e1, e2, e3}` se trata como azúcar sintáctico para `new Vector<type>(e1, e2, e3)`. La detección se realiza mediante lookahead sobre los tokens hasta el `}` correspondiente: se considera array literal si hay una coma a profundidad 0 y no hay palabras clave de bloque.
- **Creación con tamaño `new Type[size]`**: Sintaxis para crear un arreglo con tamaño especificado, opcionalmente con un inicializador `{initExpr}`.

## 9.7. Implementación en la VM

**Estructura `VectorObject`**:
```cpp
struct VectorObject {
    std::vector<double> elements;           // números
    std::vector<std::string> stringElements; // strings
    std::vector<std::string> handleTypes;    // tipos de handles
    std::vector<bool> boolElements;          // booleanos
    int currentIndex = -1;                   // para iteración
};
```

Se usan arreglos paralelos porque un vector puede contener elementos de diferentes tipos (si es `Vector[Object]`). La VM determina el tipo de cada elemento al hacer `append` y lo almacena en el arreglo correspondiente.

**Instrucción `VNEW`**: Crea un `VectorObject` vacío y devuelve un handle.

**Función `vector_get`**: Recibe handle e índice. Busca el vector y, según el tipo de almacenamiento del elemento en esa posición, retorna el valor correspondiente.

**Función `vector_set`**: Similar a `get`, pero escribe en la posición. Si el índice es mayor o igual al tamaño actual, el vector se extiende automáticamente con valores por defecto.

**Método `size`**: Devuelve el número de elementos.

**Método `append`**: Detecta el tipo del argumento y lo agrega a los arreglos correspondientes.

**Iteración**: Las funciones `vector_next` y `vector_current` manejan el iterador interno, permitiendo la iteración en bucles `for`.

# 10. El Literal `null`

Para el lenguaje HULK se incorporó dentro del diseño el literal `null` para representar la ausencia de un valor de tipo referencia. El literal `null` es de tipo `Object` (la raíz de la jerarquía) y se puede utilizar en cualquier contexto donde se espere un tipo de referencia: asignaciones, comparaciones y paso de argumentos.

## 10.1. Sintaxis y Semántica

El literal `null` se escribe como la palabra clave `null`. Por ejemplo:

```hulk
let x = null in print(x is Object);   // true
```

`null` es un valor de tipo `Object`, por lo que es compatible con cualquier tipo de usuario (porque todo tipo hereda de `Object`). Sin embargo, no se puede asignar `null` a una variable de tipo `Number`, `String` o `Bool`, ya que estos son tipos primitivos que no aceptan valores nulos.

## 10.2. Comparaciones con `null`

Las reglas de igualdad (`==` y `!=`) permiten comparar `null` con cualquier tipo de usuario:
- `x == null` y `x != null` son válidos para cualquier `x` de tipo de usuario.
- `null == null` también es válido.
- No se permite `null == 5` ni `null == "hola"`, porque los primitivos no pueden ser `null`. 

Esto es útil para verificar si una referencia apunta a un objeto o está vacía, como en el caso de estructuras de datos recursivas.

## 10.3. Implementación en el Compilador

**Análisis Léxico**: La palabra clave `null` se tokeniza como `KW_NULL`.

**Análisis Sintáctico**: Cuando se encuentra `KW_NULL`, se crea un nodo `NullLiteralNode` en el AST.

**Análisis Semántico**: El nodo `NullLiteralNode` tiene tipo `Object`. Las reglas de igualdad se han modificado para permitir comparaciones entre `Object` (el tipo de `null`) y cualquier tipo de usuario.

**Generación de Código**: El literal `null` genera `t = 0` en BANNER.

**Máquina Virtual**: La VM maneja `null` con un **dummy en el heap** en el índice 0. Esto asegura que el valor `0` (que representa `null`) no colisione con los objetos reales, que comienzan en el índice 1. Cuando se almacena `null` en un atributo o variable, se guarda como `0`, y la VM sabe que ese valor representa `null` en lugar de un handle válido.

## 10.4. Ejemplo: Árbol Binario con `null`

El siguiente ejemplo muestra el uso de `null` para representar hijos ausentes en un árbol binario:

```hulk
type Node(value, left, right) {
    sum() => value + (if (left != null) left.sum() else 0)
                   + (if (right != null) right.sum() else 0);
}

function buildTree(depth: Number, base: Number): Node {
    if (depth == 0) new Node(base, null, null)
    else {
        let left = buildTree(depth-1, base*2),
            right = buildTree(depth-1, base*2+1)
        in new Node(base, left, right);
    }
}

let tree = buildTree(3, 1) in print(tree.sum());
```

**Explicación**: El programa construye un árbol binario completo de profundidad 3. Cada nodo tiene un valor `base` y los hijos izquierdo y derecho se construyen recursivamente. Las hojas (profundidad 0) tienen `null` como hijos. El método `sum()` calcula la suma de todos los valores del árbol, verificando con `!= null` si un hijo existe antes de llamar recursivamente. Esto evita errores de desreferenciación de `null`. La salida del programa es `120` (la suma de todos los nodos del árbol).

# 11. Pruebas y Validación

El compilador fue validado mediante una suite de pruebas que cubre todas las características del lenguaje. La suite incluye pruebas "ok" que deben compilar y ejecutarse correctamente, y pruebas "error" que deben fallar con códigos de salida específicos.

## 11.1. Resultados de Pruebas

| Suite                     | Pasadas | Fallidas | Notas                                                                      |
| ------------------------- | ------- | -------- | -------------------------------------------------------------------------- |
| `evals/ok/`               | 58      | 26       | 26 son features no implementados (generators, interfaces, lambdas, macros) |
| `evals/errors/lexical/`   | 5       | 0        | Errores léxicos todos detectados                                           |
| `evals/errors/syntactic/` | 9       | 0        | Errores sintácticos todos detectados                                       |
| `evals/errors/semantic/`  | 17      | 0        | Errores semánticos todos detectados                                        |
| **Total**                 | **89**  | **26**   |                                                                            |

## 11.2. Validación de Características

Las pruebas cubren todas las características del lenguaje:

**Expresiones y Operadores**:
- Aritméticas: suma, resta, multiplicación, división, módulo, potenciación.
- Relacionales: `<`, `>`, `<=`, `>=`, `==`, `!=`.
- Lógicas: `&`, `|`, `!`.
- Concatenación: `@`, `@@`.

**Control de Flujo**:
- `if` / `elif` / `else` con tipado correcto.
- `while` con condiciones booleanas.
- `for` sobre rangos y vectores.

**Funciones**:
- Definición y llamada con parámetros tipados o inferidos.
- Recursión.
- Funciones built-in: `sin`, `cos`, `tan`, `sqrt`, `exp`, `log`, `rand`, `range`, `print`.

**Tipos y Objetos**:
- Definición de tipos con atributos y métodos.
- Herencia simple.
- Sobrescritura de métodos.
- Despacho virtual.
- `self` y `base`.
- `is` y `as` para verificación de tipo.
- Atributos privados.

**Vectores**:
- Literales `[e1, e2, ...]`.
- Comprensión `[expr | var in iterable]`.
- Acceso y asignación por índice.
- Métodos `size()` y `append()`.
- Iteración con `for`.
- Arreglos literales `{...}`.
- Creación con tamaño `new Type[size]`.

**`null`**:
- Literal `null`.
- Comparaciones con `null`.
- Uso en estructuras recursivas.

## 11.3. Validación de Errores

El compilador detecta y reporta correctamente:

**Errores Léxicos**:
- Caracteres inválidos.
- Strings sin cerrar.
- Escapes inválidos en strings.
- Números mal formados.

**Errores Sintácticos**:
- Tokens inesperados.
- Paréntesis no balanceados.
- Estructuras mal formadas.

**Errores Semánticos**:
- Variables no declaradas.
- Tipos incompatibles.
- Funciones redeclaradas.
- Ciclos en herencia.
- Tipos no iterables en `for`.
- Métodos sin sobrescritura correcta.

# 12. Conclusiones

El desarrollo del compilador HULK ha culminado en una implementación completa y funcional que abarca no solo las características base del lenguaje —expresiones, variables, funciones, condicionales, ciclos y un sistema de tipos con herencia y polimorfismo—, sino también extensiones significativas como la incorporación de vectores con sintaxis de comprensión, acceso por índice y creación con tamaño, junto con el literal null para representar la ausencia de valor. La arquitectura resultante, estructurada en fases bien diferenciadas (análisis léxico, sintáctico, semántico, generación de código y ejecución) y apoyada en el patrón Visitor para el recorrido del AST, proporciona un diseño modular que facilita la extensibilidad y el mantenimiento. Adicionalmente, el compilador ofrece dos rutas de generación de código: una hacia la representación intermedia BANNER, ejecutada por una máquina virtual con soporte robusto para objetos, herencia y despacho virtual, y otra hacia C, que permite la obtención de ejecutables nativos mediante GCC.

El compilador se encuentra en un estado funcional que permite ejecutar programas HULK complejos, incluyendo aquellos con recursión, estructuras de datos dinámicas y manipulación de objetos. Este trabajo no solo demuestra la viabilidad de construir un compilador completo de forma manual, sino que también sienta una base sólida para la enseñanza de compiladores y para la futura exploración de características más avanzadas del lenguaje, como protocolos, macros o funciones de orden superior.

# Referencias

- Nystrom, R. (2021). Crafting Interpreters. Genever Benning. https://craftinginterpreters.com/
- Aho, A. V., Lam, M. S., Sethi, R., & Ullman, J. D. (2006). Compilers: Principles, Techniques, and Tools (2nd ed.). Addison-Wesley. (Conocido como el "Dragon Book")
- Pratt, V. R. (1973). Top Down Operator Precedence. In Proceedings of the 1st Annual ACM SIGACT-SIGPLAN Symposium on Principles of Programming Languages.
- Gamma, E., Helm, R., Johnson, R., & Vlissides, J. (1994). Design Patterns: Elements of Reusable Object-Oriented Software. Addison-Wesley.
- Abelson, H., Sussman, G. J., & Sussman, J. (1996). Structure and Interpretation of Computer Programs (2nd ed.). MIT Press.