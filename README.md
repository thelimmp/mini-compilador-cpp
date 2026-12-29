# Mini Compilador, Optimizador e Intérprete en C++17 (`minic`)

[![CI](https://github.com/thelimmp/mini-compilador-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/thelimmp/mini-compilador-cpp/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![License: MIT](https://img.shields.io/badge/License-MIT-10B981?style=flat-square)

Compilador modular completo en **C++17** (sin dependencias externas) para un lenguaje de programación estructurado con palabras clave en español (`inicio ... fin`, `entero`, `decimal`, `cadena`, `booleano`, `si / sino`, `mientras`, `romper`, `continuar`, `ver`). Evolución desde el prototipo de **Compiladores (V Ciclo — EPIS, UNA Puno)** hacia un pipeline real de 5 fases con **AST, ámbitos léxicos, optimizador, intérprete y transpilador a C++17**.

## Arquitectura (Pipeline de 5 fases)

```text
Código fuente (.mc)
   │
   ▼
1. Lexer O(n)          → Tokens con línea/columna (sin std::regex; soporta // y /* */)
   │
   ▼
2. Parser (RD)         → AST tipado con std::unique_ptr y precedencia completa
   │
   ▼
3. Analizador Semántico→ Tabla de símbolos con ámbitos anidados y chequeo de tipos
   │
   ▼
4. Optimizador AST     → Constant folding, simplificación algebraica y dead code elim.
   │
   ├─► 5a. Intérprete  → Ejecución directa (cortocircuito &&/||, límite anti-bucle infinito)
   └─► 5b. Codegen C++ → Transpilación a C++17 nativo compilable con g++ (--emit-cpp)
```

## Sintaxis del lenguaje (`.mc`)

```text
inicio
    entero A = 8;
    decimal B = 5.2;
    decimal resultado = A + 3 * (B * 5);   // 86

    si (resultado > 50 && verdadero) {
        ver "Resultado: ", resultado;
    } sino {
        ver "Valor menor o igual a 50";
    }
fin
```

- **Tipos:** `entero`, `decimal`, `cadena`, `booleano` (`verdadero` / `falso`).
- **Operadores:** `+ - * / %`, negativos unarios `-x`, relacionales `== != < <= > >=`, lógicos con cortocircuito `&& || !`, concatenación de `cadena`.
- **Control de flujo:** `si / sino si / sino`, `mientras`, `romper`, `continuar`.
- **Comentarios:** `// línea` y `/* bloque */`.

## Compilación

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude \
  src/lexer.cpp src/ast.cpp src/parser.cpp src/semantic.cpp \
  src/optimizer.cpp src/interpreter.cpp src/codegen.cpp src/main.cpp \
  -o minic
```

## Uso

```bash
# Ejecutar ejemplos
./minic examples/calculadora_decimales.mc
./minic examples/fibonacci.mc
./minic examples/primos_y_factorial.mc

# Inspeccionar tokens, AST antes/después y estadísticas de optimización
./minic examples/fibonacci.mc --tokens
./minic examples/optimizacion_demo.mc --ast --opt-stats

# Solo validar (léxico + sintáctico + semántico)
./minic examples/fibonacci.mc --check

# Transpilar a C++17 nativo y compilarlo
./minic examples/fibonacci.mc --emit-cpp -o fib_gen.cpp
g++ -std=c++17 -Wall -Wextra -Werror -O2 fib_gen.cpp -o fib_gen
./fib_gen
```

## Estructura del proyecto

```text
mini-compilador-cpp/
├── .github/workflows/ci.yml   # Compilación -Werror, tests y equivalencia C++17 en CI
├── include/                   # Headers de cada fase (token, lexer, ast, parser, semantic, optimizer, interpreter, codegen)
├── src/                       # Implementaciones C++17 + CLI (main.cpp)
├── tests/
│   └── test_compiler.cpp      # Pruebas unitarias de las 5 fases
├── examples/
│   ├── calculadora_decimales.mc
│   ├── fibonacci.mc
│   ├── primos_y_factorial.mc
│   └── optimizacion_demo.mc
├── .gitignore
├── LICENSE
└── README.md
```

## Pruebas unitarias

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude \
  src/lexer.cpp src/ast.cpp src/parser.cpp src/semantic.cpp \
  src/optimizer.cpp src/interpreter.cpp src/codegen.cpp tests/test_compiler.cpp \
  -o test_compiler
./test_compiler
```

## Licencia

Distribuido bajo la licencia [MIT](LICENSE).
