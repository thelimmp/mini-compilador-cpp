#include "ast.hpp"

#include <sstream>

namespace minic {
namespace {

std::string formatDoubleCompact(double val) {
    std::ostringstream oss;
    oss << val;
    return oss.str();
}

void dumpExpr(const Expr& expr, std::ostringstream& out, int indent) {
    std::string pad(static_cast<size_t>(indent) * 2, ' ');
    if (auto* lit = dynamic_cast<const LiteralExpr*>(&expr)) {
        out << pad << "Literal(" << valueTypeName(lit->valueType) << ": ";
        if (auto* iv = std::get_if<long long>(&lit->value)) {
            out << *iv;
        } else if (auto* dv = std::get_if<double>(&lit->value)) {
            out << formatDoubleCompact(*dv);
        } else if (auto* sv = std::get_if<std::string>(&lit->value)) {
            out << '"' << *sv << '"';
        } else if (auto* bv = std::get_if<bool>(&lit->value)) {
            out << (*bv ? "verdadero" : "falso");
        }
        out << ")\n";
    } else if (auto* var = dynamic_cast<const VarExpr*>(&expr)) {
        out << pad << "Var(" << var->nombre << ")\n";
    } else if (auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        out << pad << "Unary(" << un->op << ")\n";
        dumpExpr(*un->operand, out, indent + 1);
    } else if (auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        out << pad << "Binary(" << bin->op << ")\n";
        dumpExpr(*bin->left, out, indent + 1);
        dumpExpr(*bin->right, out, indent + 1);
    }
}

void dumpStmt(const Stmt& stmt, std::ostringstream& out, int indent) {
    std::string pad(static_cast<size_t>(indent) * 2, ' ');
    if (auto* decl = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        out << pad << "VarDecl(" << valueTypeName(decl->declType) << " " << decl->nombre << ")\n";
        if (decl->init) dumpExpr(*decl->init, out, indent + 1);
    } else if (auto* asg = dynamic_cast<const AssignStmt*>(&stmt)) {
        out << pad << "Assign(" << asg->nombre << ")\n";
        dumpExpr(*asg->value, out, indent + 1);
    } else if (auto* pr = dynamic_cast<const PrintStmt*>(&stmt)) {
        out << pad << "Ver\n";
        for (const auto& a : pr->args) dumpExpr(*a, out, indent + 1);
    } else if (auto* blk = dynamic_cast<const BlockStmt*>(&stmt)) {
        out << pad << "Block\n";
        for (const auto& s : blk->statements) dumpStmt(*s, out, indent + 1);
    } else if (auto* ifs = dynamic_cast<const IfStmt*>(&stmt)) {
        out << pad << "Si\n";
        dumpExpr(*ifs->condition, out, indent + 1);
        out << pad << "  Entonces\n";
        dumpStmt(*ifs->thenBranch, out, indent + 2);
        if (ifs->elseBranch) {
            out << pad << "  Sino\n";
            dumpStmt(*ifs->elseBranch, out, indent + 2);
        }
    } else if (auto* wh = dynamic_cast<const WhileStmt*>(&stmt)) {
        out << pad << "Mientras\n";
        dumpExpr(*wh->condition, out, indent + 1);
        dumpStmt(*wh->body, out, indent + 1);
    } else if (dynamic_cast<const BreakStmt*>(&stmt)) {
        out << pad << "Romper\n";
    } else if (dynamic_cast<const ContinueStmt*>(&stmt)) {
        out << pad << "Continuar\n";
    }
}

}  // namespace

const char* valueTypeName(ValueType type) {
    switch (type) {
        case ValueType::Entero: return "entero";
        case ValueType::Decimal: return "decimal";
        case ValueType::Cadena: return "cadena";
        case ValueType::Booleano: return "booleano";
        case ValueType::Invalido: return "invalido";
    }
    return "invalido";
}

const char* cppTypeName(ValueType type) {
    switch (type) {
        case ValueType::Entero: return "long long";
        case ValueType::Decimal: return "double";
        case ValueType::Cadena: return "std::string";
        case ValueType::Booleano: return "bool";
        case ValueType::Invalido: return "int";
    }
    return "int";
}

std::string formatAST(const Program& program) {
    std::ostringstream out;
    out << "Program\n";
    for (const auto& stmt : program.statements) {
        dumpStmt(*stmt, out, 1);
    }
    return out.str();
}

}  // namespace minic
