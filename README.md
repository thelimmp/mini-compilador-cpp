# Mini Compilador, Optimizador e Intérprete en C++17 (`minic`)

[![CI](https://github.com/thelimmp/mini-compilador-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/thelimmp/mini-compilador-cpp/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Licencia: MIT](https://img.shields.io/badge/Licencia-MIT-10B981?style=flat-square)

Compilador modular completo en **C++17** (sin dependencias externas) para un lenguaje estructurado con palabras clave en español (`inicio ... fin`, `entero`, `decimal`, `cadena`, `booleano`, `si / sino`, `mientras`, `romper`, `continuar`, `ver`). Implementa un pipeline real de **5 fases** con **AST, ámbitos léxicos, optimizador, intérprete y transpilador a C++17**.

## Características principales

- **Lexer `O(n)` sin `std::regex`:** tokens con línea/columna exacta y soporte de comentarios `//` y `/* */`.
- **Parser descendente recursivo:** genera un AST tipado con `std::unique_ptr` y precedencia completa de operadores.
- **Analizador semántico:** tabla de símbolos con ámbitos anidados, chequeo de tipos y detección de errores.
- **Optimizador AST:** *constant folding*, simplificación algebraica y eliminación de código muerto.
- **Doble backend:** intérprete directo (cortocircuito `&&`/`||` y límite anti-bucle infinito) y transpilador a C++17 nativo (`--emit-cpp`).

## Arquitectura (Pipeline de 5 fases)

```text
Código fuente (.mc)
   │
   ▼
1. Lexer O(n)          → Tokens con línea/columna (soporta // y /* */)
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
   ├─► 5a. Intérprete  → Ejecución directa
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
- **Operadores:** `+ - * / %`, unario `-x`, relacionales `== != < <= > >=`, lógicos `&& || !`, concatenación de `cadena`.
- **Control de flujo:** `si / sino si / sino`, `mientras`, `romper`, `continuar`.

## Inicio rápido

```bash
git clone https://github.com/thelimmp/mini-compilador-cpp.git
cd mini-compilador-cpp

g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude \
  src/lexer.cpp src/ast.cpp src/parser.cpp src/semantic.cpp \
  src/optimizer.cpp src/interpreter.cpp src/codegen.cpp src/main.cpp \
  -o minic

# Ejecutar ejemplos
./minic examples/calculadora_decimales.mc
./minic examples/fibonacci.mc
./minic examples/optimizacion_demo.mc --ast --opt-stats

# Solo validar o transpilar a C++17 nativo
./minic examples/fibonacci.mc --check
./minic examples/fibonacci.mc --emit-cpp -o fib_gen.cpp
```

## Pruebas y CI

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude \
  src/lexer.cpp src/ast.cpp src/parser.cpp src/semantic.cpp \
  src/optimizer.cpp src/interpreter.cpp src/codegen.cpp tests/test_compiler.cpp \
  -o test_compiler
./test_compiler
```

GitHub Actions (`.github/workflows/ci.yml`) compila con `-Wall -Wextra -Werror`, corre las pruebas unitarias de las 5 fases y verifica la equivalencia entre el intérprete y el código C++17 generado.

## Estructura del proyecto

```text
mini-compilador-cpp/
├── .github/workflows/ci.yml   # Compilación -Werror, tests y equivalencia C++17
├── include/                   # Headers de cada fase (token, lexer, ast, parser, ...)
├── src/                       # Implementaciones C++17 + CLI (main.cpp)
├── tests/test_compiler.cpp    # Pruebas unitarias de las 5 fases
├── examples/                  # Programas de ejemplo en .mc
├── LICENSE
└── README.md
```

## Autor y Licencia

Desarrollado por **Andersson C.** ([@thelimmp](https://github.com/thelimmp)).  
Distribuido bajo la licencia [MIT](LICENSE).
