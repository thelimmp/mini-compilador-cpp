#include "ast.hpp"
#include "codegen.hpp"
#include "interpreter.hpp"
#include "lexer.hpp"
#include "optimizer.hpp"
#include "parser.hpp"
#include "semantic.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const std::string& label) {
    if (cond) {
        std::cout << "[PASS] " << label << "\n";
        ++g_passed;
    } else {
        std::cerr << "[FAIL] " << label << "\n";
        ++g_failed;
    }
}

struct CompileBundle {
    bool ok = false;
    std::string stageError;
    minic::Program program;
    minic::OptStats stats;
    std::string output;
};

CompileBundle runPipeline(const std::string& src, bool optimize = true, long long maxSteps = 100000) {
    CompileBundle b;
    minic::Lexer lexer(src);
    auto lex = lexer.tokenize();
    if (!lex.errors.empty()) {
        b.stageError = "lex:" + lex.errors.front().mensaje;
        return b;
    }
    minic::Parser parser(lex.tokens);
    auto parsed = parser.parse();
    if (!parsed.errors.empty()) {
        b.stageError = "parse:" + parsed.errors.front().mensaje;
        return b;
    }
    minic::SemanticAnalyzer sem;
    auto semRes = sem.analyze(parsed.program);
    if (!semRes.errors.empty()) {
        b.stageError = "sem:" + semRes.errors.front().mensaje;
        return b;
    }
    if (optimize) {
        minic::Optimizer opt;
        b.stats = opt.optimize(parsed.program);
    }
    std::ostringstream out;
    minic::Interpreter interp(out, maxSteps);
    auto run = interp.execute(parsed.program);
    if (!run.ok) {
        b.stageError = "run:" + run.error;
        return b;
    }
    b.ok = true;
    b.output = out.str();
    b.program = std::move(parsed.program);
    return b;
}

void testLexerAndComments() {
    std::string src = R"(
        // comentario de linea
        /* comentario
           multilinea */
        inicio
            cadena s = "hola\nmundo";
            entero x = 42;
            decimal y = 3.14;
            booleano ok = verdadero && !falso;
        fin
    )";
    minic::Lexer lexer(src);
    auto res = lexer.tokenize();
    check(res.errors.empty(), "lexer sin errores con comentarios y escapes");
    check(res.tokens.back().tipo == minic::TokenType::EndOfFile, "lexer termina en EOF");

    minic::Lexer bad("inicio cadena s = \"sin cerrar; fin");
    check(!bad.tokenize().errors.empty(), "lexer detecta cadena sin cerrar");

    minic::Lexer badChar("inicio entero x = 5 @ 2; fin");
    check(!badChar.tokenize().errors.empty(), "lexer detecta caracter invalido");
}

void testDecimalsAndPrecedence() {
    std::string src = R"(
        inicio
            entero A = 8;
            decimal B = 5.2;
            decimal resultado = A + 3 * (B * 5);
            ver resultado;
            ver -(A - 3);
            ver 10 + 2 * 3 - 4 / 2;
        fin
    )";
    auto res = runPipeline(src);
    check(res.ok, "calculadora de decimales compila y ejecuta");
    check(res.output == "86\n-5\n14\n", "resultado exacto 86, -5 y 14");
}

void testScopingAndSemanticErrors() {
    std::string okScope = R"(
        inicio
            entero x = 10;
            si (verdadero) {
                entero x = 20;
                ver x;
            }
            ver x;
        fin
    )";
    auto sOk = runPipeline(okScope);
    check(sOk.ok && sOk.output == "20\n10\n", "scoping lexico anidado funciona");

    auto undecl = runPipeline("inicio x = 5; fin");
    check(!undecl.ok && undecl.stageError.rfind("sem:", 0) == 0, "semantico detecta variable no declarada");

    auto redecl = runPipeline("inicio entero a = 1; entero a = 2; fin");
    check(!redecl.ok && redecl.stageError.rfind("sem:", 0) == 0, "semantico detecta redeclaracion");

    auto badType = runPipeline("inicio entero a = 3.5; fin");
    check(!badType.ok && badType.stageError.rfind("sem:", 0) == 0, "semantico rechaza decimal->entero");

    auto badCond = runPipeline("inicio si (5) { ver 1; } fin");
    check(!badCond.ok && badCond.stageError.rfind("sem:", 0) == 0, "semantico exige booleano en 'si'");

    auto badBreak = runPipeline("inicio romper; fin");
    check(!badBreak.ok && badBreak.stageError.rfind("sem:", 0) == 0, "semantico rechaza romper fuera de bucle");
}

void testOptimizerAndEquivalence() {
    std::string src = R"(
        inicio
            entero x = 3 * (5 + 2) + 10 / 2;
            entero y = x + 0;
            entero z = y * 1;
            entero cero = z * 0;
            si (verdadero) {
                ver z, ":", cero;
            } sino {
                ver "muerta";
            }
            mientras (falso) {
                ver "nunca";
            }
            entero i = 0;
            mientras (i < 5) {
                i = i + 1;
                si (i == 2) {
                    romper;
                    ver "inalcanzable";
                }
                ver i;
            }
        fin
    )";
    auto noOpt = runPipeline(src, false);
    auto opt = runPipeline(src, true);
    check(noOpt.ok && opt.ok, "demo de optimizacion compila con y sin -O");
    check(noOpt.output == opt.output, "salida identica antes y despues de optimizar");
    check(opt.output == "26:0\n1\n", "salida exacta 26:0 y 1");
    check(opt.stats.constantFoldings >= 3, "constant folding aplicado");
    check(opt.stats.algebraicSimplifications >= 3, "simplificaciones algebraicas aplicadas");
    check(opt.stats.deadBranchesEliminated >= 2, "ramas muertas eliminadas");
    check(opt.stats.unreachableStmtsEliminated >= 1, "sentencias inalcanzables eliminadas");
}

void testRuntimeProtectionsAndCodegen() {
    auto div0 = runPipeline("inicio entero x = 10 / 0; ver x; fin");
    check(!div0.ok && div0.stageError.rfind("run:", 0) == 0, "division por cero controlada");

    auto inf = runPipeline("inicio mientras (verdadero) { entero a = 1; } fin", true, 500);
    check(!inf.ok && inf.stageError.rfind("run:", 0) == 0, "proteccion contra bucle infinito");

    auto fib = runPipeline(R"(
        inicio
            entero a = 0;
            entero b = 1;
            entero i = 0;
            mientras (i < 7) {
                ver a;
                entero t = a + b;
                a = b;
                b = t;
                i = i + 1;
            }
        fin
    )");
    check(fib.ok && fib.output == "0\n1\n1\n2\n3\n5\n8\n", "Fibonacci produce primeros 7 terminos exactos");

    std::string cpp = minic::emitCpp17(fib.program);
    check(cpp.find("int main()") != std::string::npos && cpp.find("while") != std::string::npos,
          "transpilador emite codigo C++17 valido");
}

}  // namespace

int main() {
    testLexerAndComments();
    testDecimalsAndPrecedence();
    testScopingAndSemanticErrors();
    testOptimizerAndEquivalence();
    testRuntimeProtectionsAndCodegen();

    std::cout << "\nResumen: " << g_passed << " pasaron, " << g_failed << " fallaron.\n";
    return g_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
