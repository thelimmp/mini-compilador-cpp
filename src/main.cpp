#include "ast.hpp"
#include "codegen.hpp"
#include "interpreter.hpp"
#include "lexer.hpp"
#include "optimizer.hpp"
#include "parser.hpp"
#include "semantic.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

void printHelp(const char* prog) {
    std::cout
        << "Uso: " << prog << " <archivo.mc> [opciones]\n\n"
        << "Opciones:\n"
        << "  --file <ruta>     Archivo fuente (.mc) a compilar/ejecutar.\n"
        << "  --tokens          Muestra los tokens producidos por el Lexer.\n"
        << "  --ast             Muestra el AST antes y despues de optimizar.\n"
        << "  --opt-stats       Muestra el resumen de optimizaciones aplicadas.\n"
        << "  --no-opt          Desactiva la fase de optimizacion del AST.\n"
        << "  --check           Solo valida (lexico + sintactico + semantico) sin ejecutar.\n"
        << "  --emit-cpp        Transpila a codigo C++17 (imprime en stdout o usa -o).\n"
        << "  -o <salida.cpp>   Archivo destino cuando se usa --emit-cpp.\n"
        << "  --help, -h        Muestra esta ayuda.\n";
}

bool readFile(const std::string& path, std::string& out) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string inputPath;
    std::string outputPath;
    bool showTokens = false;
    bool showAst = false;
    bool showOptStats = false;
    bool noOpt = false;
    bool checkOnly = false;
    bool emitCpp = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printHelp(argv[0]);
            return 0;
        } else if (arg == "--tokens") {
            showTokens = true;
        } else if (arg == "--ast") {
            showAst = true;
        } else if (arg == "--opt-stats") {
            showOptStats = true;
        } else if (arg == "--no-opt") {
            noOpt = true;
        } else if (arg == "--check") {
            checkOnly = true;
        } else if (arg == "--emit-cpp") {
            emitCpp = true;
        } else if (arg == "--file") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --file requiere una ruta.\n";
                return 1;
            }
            inputPath = argv[++i];
        } else if (arg == "-o") {
            if (i + 1 >= argc) {
                std::cerr << "Error: -o requiere una ruta de salida.\n";
                return 1;
            }
            outputPath = argv[++i];
        } else if (!arg.empty() && arg[0] != '-' && inputPath.empty()) {
            inputPath = arg;
        } else {
            std::cerr << "Error: opcion desconocida '" << arg << "'. Usa --help.\n";
            return 1;
        }
    }

    if (inputPath.empty()) {
        printHelp(argv[0]);
        return 1;
    }

    std::string source;
    if (!readFile(inputPath, source)) {
        std::cerr << "Error: no se pudo abrir el archivo '" << inputPath << "'.\n";
        return 1;
    }

    // 1. Lexer
    minic::Lexer lexer(source);
    auto lexRes = lexer.tokenize();
    if (showTokens) {
        std::cout << "=== TOKENS ===\n";
        for (const auto& t : lexRes.tokens) {
            std::cout << "  [" << t.linea << ":" << t.columna << "] "
                      << minic::tokenTypeName(t.tipo)
                      << (t.lexema.empty() ? "" : " ('" + t.lexema + "')") << "\n";
        }
        std::cout << "\n";
    }
    if (!lexRes.errors.empty()) {
        for (const auto& e : lexRes.errors) std::cerr << e.format() << "\n";
        return 1;
    }

    // 2. Parser -> AST
    minic::Parser parser(lexRes.tokens);
    auto parseRes = parser.parse();
    if (!parseRes.errors.empty()) {
        for (const auto& e : parseRes.errors) std::cerr << e.format() << "\n";
        return 1;
    }

    // 3. Análisis Semántico
    minic::SemanticAnalyzer sem;
    auto semRes = sem.analyze(parseRes.program);
    if (!semRes.errors.empty()) {
        for (const auto& e : semRes.errors) std::cerr << e.format() << "\n";
        return 1;
    }

    if (showAst) {
        std::cout << "=== AST ANTES DE OPTIMIZAR ===\n"
                  << minic::formatAST(parseRes.program) << "\n";
    }

    // 4. Optimización del AST
    minic::OptStats stats;
    if (!noOpt) {
        minic::Optimizer opt;
        stats = opt.optimize(parseRes.program);
        if (showAst) {
            std::cout << "=== AST OPTIMIZADO ===\n"
                      << minic::formatAST(parseRes.program) << "\n";
        }
    }

    if (showOptStats) {
        std::cout << "=== OPTIMIZACIONES ===\n"
                  << "  Plegado de constantes:        " << stats.constantFoldings << "\n"
                  << "  Simplificaciones algebraicas: " << stats.algebraicSimplifications << "\n"
                  << "  Ramas muertas eliminadas:     " << stats.deadBranchesEliminated << "\n"
                  << "  Sentencias inalcanzables:     " << stats.unreachableStmtsEliminated << "\n"
                  << "  Total:                        " << stats.total() << "\n\n";
    }

    if (checkOnly) {
        std::cout << "OK: sin errores lexicos, sintacticos ni semanticos.\n";
        return 0;
    }

    // 5a. Transpilación a C++17
    if (emitCpp) {
        std::string cppCode = minic::emitCpp17(parseRes.program);
        if (!outputPath.empty()) {
            std::ofstream out(outputPath);
            if (!out.is_open()) {
                std::cerr << "Error: no se pudo escribir '" << outputPath << "'.\n";
                return 1;
            }
            out << cppCode;
            std::cout << "Codigo C++17 generado en: " << outputPath << "\n";
        } else {
            std::cout << cppCode;
        }
        return 0;
    }

    // 5b. Interpretación
    minic::Interpreter interp(std::cout);
    auto runRes = interp.execute(parseRes.program);
    if (!runRes.ok) {
        std::cerr << runRes.error << "\n";
        return 1;
    }
    return 0;
}
