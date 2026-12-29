#include "interpreter.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace minic {
namespace {

struct BreakSignal {};
struct ContinueSignal {};

struct RuntimeError : std::runtime_error {
    explicit RuntimeError(const std::string& msg) : std::runtime_error(msg) {}
};

std::string formatCleanDouble(double val) {
    if (std::fabs(val) == 0.0) return "0";
    std::ostringstream oss;
    oss << std::setprecision(12) << std::defaultfloat << val;
    return oss.str();
}

}  // namespace

double RuntimeValue::asDouble() const {
    if (type == ValueType::Entero) return static_cast<double>(std::get<long long>(data));
    if (type == ValueType::Decimal) return std::get<double>(data);
    throw RuntimeError("Se esperaba un valor numerico en tiempo de ejecucion.");
}

std::string RuntimeValue::toString() const {
    switch (type) {
        case ValueType::Entero: return std::to_string(std::get<long long>(data));
        case ValueType::Decimal: return formatCleanDouble(std::get<double>(data));
        case ValueType::Cadena: return std::get<std::string>(data);
        case ValueType::Booleano: return std::get<bool>(data) ? "verdadero" : "falso";
        case ValueType::Invalido: return "";
    }
    return "";
}

Interpreter::Interpreter(std::ostream& out, long long maxSteps)
    : out_(out), maxSteps_(maxSteps) {}

void Interpreter::pushScope() {
    scopes_.emplace_back();
}

void Interpreter::popScope() {
    if (!scopes_.empty()) scopes_.pop_back();
}

void Interpreter::step(int line, int col) {
    if (++steps_ > maxSteps_) {
        std::ostringstream oss;
        oss << "[Linea " << line << ", Col " << col
            << "] Error ejecucion: limite de pasos excedido (posible bucle infinito).";
        throw RuntimeError(oss.str());
    }
}

RuntimeValue Interpreter::defaultValue(ValueType type) const {
    switch (type) {
        case ValueType::Entero: return {ValueType::Entero, 0LL};
        case ValueType::Decimal: return {ValueType::Decimal, 0.0};
        case ValueType::Cadena: return {ValueType::Cadena, std::string("")};
        case ValueType::Booleano: return {ValueType::Booleano, false};
        case ValueType::Invalido: return {ValueType::Invalido, 0LL};
    }
    return {ValueType::Invalido, 0LL};
}

void Interpreter::declareVar(const std::string& name, RuntimeValue val) {
    scopes_.back()[name] = std::move(val);
}

void Interpreter::assignVar(const std::string& name, RuntimeValue val, int line, int col) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            if (found->second.type == ValueType::Decimal && val.type == ValueType::Entero) {
                found->second = {ValueType::Decimal, val.asDouble()};
            } else {
                found->second = std::move(val);
            }
            return;
        }
    }
    std::ostringstream oss;
    oss << "[Linea " << line << ", Col " << col << "] Error ejecucion: variable no definida '" << name << "'.";
    throw RuntimeError(oss.str());
}

RuntimeValue Interpreter::getVar(const std::string& name, int line, int col) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return found->second;
    }
    std::ostringstream oss;
    oss << "[Linea " << line << ", Col " << col << "] Error ejecucion: variable no definida '" << name << "'.";
    throw RuntimeError(oss.str());
}

RunResult Interpreter::execute(const Program& program) {
    steps_ = 0;
    scopes_.clear();
    pushScope();
    try {
        for (const auto& stmt : program.statements) {
            execStmt(*stmt);
        }
        popScope();
        return {true, "", steps_};
    } catch (const RuntimeError& e) {
        popScope();
        return {false, e.what(), steps_};
    } catch (const BreakSignal&) {
        return {false, "Error ejecucion: 'romper' fuera de bucle.", steps_};
    } catch (const ContinueSignal&) {
        return {false, "Error ejecucion: 'continuar' fuera de bucle.", steps_};
    }
}

void Interpreter::execBlock(const BlockStmt& block) {
    pushScope();
    try {
        for (const auto& stmt : block.statements) {
            execStmt(*stmt);
        }
    } catch (...) {
        popScope();
        throw;
    }
    popScope();
}

void Interpreter::execStmt(const Stmt& stmt) {
    step(stmt.linea, stmt.columna);

    if (auto* decl = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        RuntimeValue val = decl->init ? evalExpr(*decl->init) : defaultValue(decl->declType);
        if (decl->declType == ValueType::Decimal && val.type == ValueType::Entero) {
            val = {ValueType::Decimal, val.asDouble()};
        }
        declareVar(decl->nombre, std::move(val));
    } else if (auto* asg = dynamic_cast<const AssignStmt*>(&stmt)) {
        RuntimeValue val = evalExpr(*asg->value);
        assignVar(asg->nombre, std::move(val), asg->linea, asg->columna);
    } else if (auto* pr = dynamic_cast<const PrintStmt*>(&stmt)) {
        for (const auto& arg : pr->args) {
            out_ << evalExpr(*arg).toString();
        }
        out_ << '\n';
    } else if (auto* blk = dynamic_cast<const BlockStmt*>(&stmt)) {
        execBlock(*blk);
    } else if (auto* ifs = dynamic_cast<const IfStmt*>(&stmt)) {
        RuntimeValue cond = evalExpr(*ifs->condition);
        if (std::get<bool>(cond.data)) {
            execBlock(*ifs->thenBranch);
        } else if (ifs->elseBranch) {
            execStmt(*ifs->elseBranch);
        }
    } else if (auto* wh = dynamic_cast<const WhileStmt*>(&stmt)) {
        while (std::get<bool>(evalExpr(*wh->condition).data)) {
            step(wh->linea, wh->columna);
            try {
                execBlock(*wh->body);
            } catch (const BreakSignal&) {
                break;
            } catch (const ContinueSignal&) {
                continue;
            }
        }
    } else if (dynamic_cast<const BreakStmt*>(&stmt)) {
        throw BreakSignal{};
    } else if (dynamic_cast<const ContinueStmt*>(&stmt)) {
        throw ContinueSignal{};
    }
}

RuntimeValue Interpreter::evalExpr(const Expr& expr) {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(&expr)) {
        return {lit->valueType, lit->value};
    }
    if (auto* var = dynamic_cast<const VarExpr*>(&expr)) {
        return getVar(var->nombre, var->linea, var->columna);
    }
    if (auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        RuntimeValue v = evalExpr(*un->operand);
        if (un->op == "-") {
            if (v.type == ValueType::Entero) return {ValueType::Entero, -std::get<long long>(v.data)};
            return {ValueType::Decimal, -std::get<double>(v.data)};
        }
        if (un->op == "!") {
            return {ValueType::Booleano, !std::get<bool>(v.data)};
        }
    }
    if (auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        const std::string& op = bin->op;
        if (op == "&&") {
            bool l = std::get<bool>(evalExpr(*bin->left).data);
            if (!l) return {ValueType::Booleano, false};
            return {ValueType::Booleano, std::get<bool>(evalExpr(*bin->right).data)};
        }
        if (op == "||") {
            bool l = std::get<bool>(evalExpr(*bin->left).data);
            if (l) return {ValueType::Booleano, true};
            return {ValueType::Booleano, std::get<bool>(evalExpr(*bin->right).data)};
        }

        RuntimeValue lv = evalExpr(*bin->left);
        RuntimeValue rv = evalExpr(*bin->right);

        if (op == "+" && lv.type == ValueType::Cadena && rv.type == ValueType::Cadena) {
            return {ValueType::Cadena, std::get<std::string>(lv.data) + std::get<std::string>(rv.data)};
        }
        if (op == "==" && lv.type == ValueType::Cadena && rv.type == ValueType::Cadena) {
            return {ValueType::Booleano, std::get<std::string>(lv.data) == std::get<std::string>(rv.data)};
        }
        if (op == "!=" && lv.type == ValueType::Cadena && rv.type == ValueType::Cadena) {
            return {ValueType::Booleano, std::get<std::string>(lv.data) != std::get<std::string>(rv.data)};
        }
        if (op == "==" && lv.type == ValueType::Booleano && rv.type == ValueType::Booleano) {
            return {ValueType::Booleano, std::get<bool>(lv.data) == std::get<bool>(rv.data)};
        }
        if (op == "!=" && lv.type == ValueType::Booleano && rv.type == ValueType::Booleano) {
            return {ValueType::Booleano, std::get<bool>(lv.data) != std::get<bool>(rv.data)};
        }

        bool bothInt = (lv.type == ValueType::Entero && rv.type == ValueType::Entero);
        if (op == "+") {
            return bothInt ? RuntimeValue{ValueType::Entero, std::get<long long>(lv.data) + std::get<long long>(rv.data)}
                           : RuntimeValue{ValueType::Decimal, lv.asDouble() + rv.asDouble()};
        }
        if (op == "-") {
            return bothInt ? RuntimeValue{ValueType::Entero, std::get<long long>(lv.data) - std::get<long long>(rv.data)}
                           : RuntimeValue{ValueType::Decimal, lv.asDouble() - rv.asDouble()};
        }
        if (op == "*") {
            return bothInt ? RuntimeValue{ValueType::Entero, std::get<long long>(lv.data) * std::get<long long>(rv.data)}
                           : RuntimeValue{ValueType::Decimal, lv.asDouble() * rv.asDouble()};
        }
        if (op == "/") {
            double rd = rv.asDouble();
            if (rd == 0.0) {
                std::ostringstream oss;
                oss << "[Linea " << bin->linea << ", Col " << bin->columna
                    << "] Error ejecucion: division por cero.";
                throw RuntimeError(oss.str());
            }
            return bothInt ? RuntimeValue{ValueType::Entero, std::get<long long>(lv.data) / std::get<long long>(rv.data)}
                           : RuntimeValue{ValueType::Decimal, lv.asDouble() / rd};
        }
        if (op == "%") {
            long long rll = std::get<long long>(rv.data);
            if (rll == 0) {
                std::ostringstream oss;
                oss << "[Linea " << bin->linea << ", Col " << bin->columna
                    << "] Error ejecucion: modulo por cero.";
                throw RuntimeError(oss.str());
            }
            return {ValueType::Entero, std::get<long long>(lv.data) % rll};
        }

        double ld = lv.asDouble();
        double rd = rv.asDouble();
        if (op == "==") return {ValueType::Booleano, ld == rd};
        if (op == "!=") return {ValueType::Booleano, ld != rd};
        if (op == "<") return {ValueType::Booleano, ld < rd};
        if (op == "<=") return {ValueType::Booleano, ld <= rd};
        if (op == ">") return {ValueType::Booleano, ld > rd};
        if (op == ">=") return {ValueType::Booleano, ld >= rd};
    }

    throw RuntimeError("Expresion no soportada en tiempo de ejecucion.");
}

}  // namespace minic
