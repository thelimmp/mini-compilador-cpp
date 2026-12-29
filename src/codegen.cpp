#include "codegen.hpp"

#include <iomanip>
#include <sstream>

namespace minic {
namespace {

std::string escapeCppString(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            case '\r': out += "\\r"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string emitExpr(const Expr& expr) {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(&expr)) {
        if (lit->valueType == ValueType::Entero) {
            return std::to_string(std::get<long long>(lit->value)) + "LL";
        }
        if (lit->valueType == ValueType::Decimal) {
            std::ostringstream oss;
            oss << std::setprecision(12) << std::defaultfloat << std::get<double>(lit->value);
            std::string s = oss.str();
            if (s.find('.') == std::string::npos && s.find('e') == std::string::npos && s.find('E') == std::string::npos) {
                s += ".0";
            }
            return s;
        }
        if (lit->valueType == ValueType::Cadena) {
            return "std::string(\"" + escapeCppString(std::get<std::string>(lit->value)) + "\")";
        }
        if (lit->valueType == ValueType::Booleano) {
            return std::get<bool>(lit->value) ? "true" : "false";
        }
    }
    if (auto* var = dynamic_cast<const VarExpr*>(&expr)) {
        return var->nombre;
    }
    if (auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        return "(" + un->op + emitExpr(*un->operand) + ")";
    }
    if (auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        return "(" + emitExpr(*bin->left) + " " + bin->op + " " + emitExpr(*bin->right) + ")";
    }
    return "0";
}

void emitStmt(const Stmt& stmt, std::ostringstream& out, int indent) {
    std::string pad(static_cast<size_t>(indent) * 4, ' ');
    if (auto* decl = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        out << pad << cppTypeName(decl->declType) << " " << decl->nombre;
        if (decl->init) {
            out << " = " << emitExpr(*decl->init);
        } else {
            switch (decl->declType) {
                case ValueType::Entero: out << " = 0LL"; break;
                case ValueType::Decimal: out << " = 0.0"; break;
                case ValueType::Cadena: out << " = \"\""; break;
                case ValueType::Booleano: out << " = false"; break;
                case ValueType::Invalido: out << " = 0"; break;
            }
        }
        out << ";\n";
    } else if (auto* asg = dynamic_cast<const AssignStmt*>(&stmt)) {
        out << pad << asg->nombre << " = " << emitExpr(*asg->value) << ";\n";
    } else if (auto* pr = dynamic_cast<const PrintStmt*>(&stmt)) {
        out << pad << "std::cout";
        for (const auto& arg : pr->args) {
            out << " << minic_fmt(" << emitExpr(*arg) << ")";
        }
        out << " << '\\n';\n";
    } else if (auto* blk = dynamic_cast<const BlockStmt*>(&stmt)) {
        out << pad << "{\n";
        for (const auto& s : blk->statements) emitStmt(*s, out, indent + 1);
        out << pad << "}\n";
    } else if (auto* ifs = dynamic_cast<const IfStmt*>(&stmt)) {
        out << pad << "if (" << emitExpr(*ifs->condition) << ") {\n";
        for (const auto& s : ifs->thenBranch->statements) emitStmt(*s, out, indent + 1);
        out << pad << "}";
        if (ifs->elseBranch) {
            if (auto* elif = dynamic_cast<const IfStmt*>(ifs->elseBranch.get())) {
                out << " else {\n";
                emitStmt(*elif, out, indent + 1);
                out << pad << "}\n";
            } else if (auto* eb = dynamic_cast<const BlockStmt*>(ifs->elseBranch.get())) {
                out << " else {\n";
                for (const auto& s : eb->statements) emitStmt(*s, out, indent + 1);
                out << pad << "}\n";
            }
        } else {
            out << "\n";
        }
    } else if (auto* wh = dynamic_cast<const WhileStmt*>(&stmt)) {
        out << pad << "while (" << emitExpr(*wh->condition) << ") {\n";
        for (const auto& s : wh->body->statements) emitStmt(*s, out, indent + 1);
        out << pad << "}\n";
    } else if (dynamic_cast<const BreakStmt*>(&stmt)) {
        out << pad << "break;\n";
    } else if (dynamic_cast<const ContinueStmt*>(&stmt)) {
        out << pad << "continue;\n";
    }
}

}  // namespace

std::string emitCpp17(const Program& program) {
    std::ostringstream out;
    out << "// Generado automaticamente por mini-compilador-cpp (minic)\n"
        << "#include <cmath>\n"
        << "#include <iomanip>\n"
        << "#include <iostream>\n"
        << "#include <sstream>\n"
        << "#include <string>\n\n"
        << "inline std::string minic_fmt(long long v) { return std::to_string(v); }\n"
        << "inline std::string minic_fmt(bool v) { return v ? \"verdadero\" : \"falso\"; }\n"
        << "inline std::string minic_fmt(const std::string& v) { return v; }\n"
        << "inline std::string minic_fmt(double v) {\n"
        << "    if (std::fabs(v) == 0.0) return \"0\";\n"
        << "    std::ostringstream oss;\n"
        << "    oss << std::setprecision(12) << std::defaultfloat << v;\n"
        << "    return oss.str();\n"
        << "}\n\n"
        << "int main() {\n";

    for (const auto& stmt : program.statements) {
        emitStmt(*stmt, out, 1);
    }

    out << "    return 0;\n"
        << "}\n";
    return out.str();
}

}  // namespace minic
