#include "semantic.hpp"

namespace minic {

void SemanticAnalyzer::pushScope() {
    scopes_.emplace_back();
}

void SemanticAnalyzer::popScope() {
    if (!scopes_.empty()) scopes_.pop_back();
}

bool SemanticAnalyzer::declare(const std::string& name, ValueType type, int line, int col) {
    auto& current = scopes_.back();
    if (current.find(name) != current.end()) {
        addError(line, col, "La variable '" + name + "' ya fue declarada en este ambito.");
        return false;
    }
    current[name] = type;
    return true;
}

ValueType SemanticAnalyzer::lookup(const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return found->second;
    }
    return ValueType::Invalido;
}

void SemanticAnalyzer::addError(int line, int col, const std::string& msg) {
    errors_.push_back({line, col, "semantico", msg});
}

bool SemanticAnalyzer::isAssignable(ValueType target, ValueType source) const {
    if (target == ValueType::Invalido || source == ValueType::Invalido) return true;
    if (target == source) return true;
    if (target == ValueType::Decimal && source == ValueType::Entero) return true;
    return false;
}

SemanticResult SemanticAnalyzer::analyze(Program& program) {
    errors_.clear();
    scopes_.clear();
    loopDepth_ = 0;

    pushScope();
    for (auto& stmt : program.statements) {
        checkStmt(*stmt);
    }
    popScope();

    return {std::move(errors_)};
}

void SemanticAnalyzer::checkBlock(BlockStmt& block) {
    pushScope();
    for (auto& stmt : block.statements) {
        checkStmt(*stmt);
    }
    popScope();
}

void SemanticAnalyzer::checkStmt(Stmt& stmt) {
    if (auto* decl = dynamic_cast<VarDeclStmt*>(&stmt)) {
        if (decl->init) {
            ValueType initType = checkExpr(*decl->init);
            if (!isAssignable(decl->declType, initType)) {
                addError(decl->linea, decl->columna,
                         std::string("No se puede asignar tipo '") + valueTypeName(initType) +
                             "' a la variable '" + decl->nombre + "' de tipo '" +
                             valueTypeName(decl->declType) + "'.");
            }
        }
        declare(decl->nombre, decl->declType, decl->linea, decl->columna);
    } else if (auto* asg = dynamic_cast<AssignStmt*>(&stmt)) {
        ValueType varType = lookup(asg->nombre);
        if (varType == ValueType::Invalido) {
            addError(asg->linea, asg->columna,
                     "Variable no declarada: '" + asg->nombre + "'.");
        }
        asg->varType = varType;
        ValueType valType = checkExpr(*asg->value);
        if (varType != ValueType::Invalido && !isAssignable(varType, valType)) {
            addError(asg->linea, asg->columna,
                     std::string("Tipo incompatible al asignar '") + valueTypeName(valType) +
                         "' a '" + asg->nombre + "' ('" + valueTypeName(varType) + "').");
        }
    } else if (auto* pr = dynamic_cast<PrintStmt*>(&stmt)) {
        for (auto& arg : pr->args) {
            checkExpr(*arg);
        }
    } else if (auto* blk = dynamic_cast<BlockStmt*>(&stmt)) {
        checkBlock(*blk);
    } else if (auto* ifs = dynamic_cast<IfStmt*>(&stmt)) {
        ValueType condType = checkExpr(*ifs->condition);
        if (condType != ValueType::Booleano && condType != ValueType::Invalido) {
            addError(ifs->linea, ifs->columna, "La condicion de 'si' debe ser booleana.");
        }
        checkBlock(*ifs->thenBranch);
        if (ifs->elseBranch) {
            checkStmt(*ifs->elseBranch);
        }
    } else if (auto* wh = dynamic_cast<WhileStmt*>(&stmt)) {
        ValueType condType = checkExpr(*wh->condition);
        if (condType != ValueType::Booleano && condType != ValueType::Invalido) {
            addError(wh->linea, wh->columna, "La condicion de 'mientras' debe ser booleana.");
        }
        ++loopDepth_;
        checkBlock(*wh->body);
        --loopDepth_;
    } else if (dynamic_cast<BreakStmt*>(&stmt)) {
        if (loopDepth_ == 0) {
            addError(stmt.linea, stmt.columna, "'romper' solo puede usarse dentro de un bucle 'mientras'.");
        }
    } else if (dynamic_cast<ContinueStmt*>(&stmt)) {
        if (loopDepth_ == 0) {
            addError(stmt.linea, stmt.columna, "'continuar' solo puede usarse dentro de un bucle 'mientras'.");
        }
    }
}

ValueType SemanticAnalyzer::checkExpr(Expr& expr) {
    if (auto* lit = dynamic_cast<LiteralExpr*>(&expr)) {
        lit->inferredType = lit->valueType;
        return lit->valueType;
    }
    if (auto* var = dynamic_cast<VarExpr*>(&expr)) {
        ValueType t = lookup(var->nombre);
        if (t == ValueType::Invalido) {
            addError(var->linea, var->columna, "Variable no declarada: '" + var->nombre + "'.");
        }
        var->inferredType = t;
        return t;
    }
    if (auto* un = dynamic_cast<UnaryExpr*>(&expr)) {
        ValueType ot = checkExpr(*un->operand);
        if (ot == ValueType::Invalido) {
            un->inferredType = ValueType::Invalido;
            return ValueType::Invalido;
        }
        if (un->op == "-") {
            if (ot != ValueType::Entero && ot != ValueType::Decimal) {
                addError(un->linea, un->columna, "El operador unario '-' requiere un numero.");
                return ValueType::Invalido;
            }
            un->inferredType = ot;
            return ot;
        }
        if (un->op == "!") {
            if (ot != ValueType::Booleano) {
                addError(un->linea, un->columna, "El operador '!' requiere un booleano.");
                return ValueType::Invalido;
            }
            un->inferredType = ValueType::Booleano;
            return ValueType::Booleano;
        }
    }
    if (auto* bin = dynamic_cast<BinaryExpr*>(&expr)) {
        ValueType lt = checkExpr(*bin->left);
        ValueType rt = checkExpr(*bin->right);
        if (lt == ValueType::Invalido || rt == ValueType::Invalido) {
            bin->inferredType = ValueType::Invalido;
            return ValueType::Invalido;
        }

        const std::string& op = bin->op;
        auto isNum = [](ValueType t) { return t == ValueType::Entero || t == ValueType::Decimal; };

        if (op == "+") {
            if (lt == ValueType::Cadena && rt == ValueType::Cadena) {
                bin->inferredType = ValueType::Cadena;
                return ValueType::Cadena;
            }
            if (isNum(lt) && isNum(rt)) {
                ValueType out = (lt == ValueType::Decimal || rt == ValueType::Decimal)
                                    ? ValueType::Decimal
                                    : ValueType::Entero;
                bin->inferredType = out;
                return out;
            }
            addError(bin->linea, bin->columna, "Operador '+' incompatible entre tipos indicados.");
            return ValueType::Invalido;
        }
        if (op == "-" || op == "*" || op == "/") {
            if (!isNum(lt) || !isNum(rt)) {
                addError(bin->linea, bin->columna, "Operador '" + op + "' requiere operandos numericos.");
                return ValueType::Invalido;
            }
            ValueType out = (lt == ValueType::Decimal || rt == ValueType::Decimal)
                                ? ValueType::Decimal
                                : ValueType::Entero;
            bin->inferredType = out;
            return out;
        }
        if (op == "%") {
            if (lt != ValueType::Entero || rt != ValueType::Entero) {
                addError(bin->linea, bin->columna, "Operador '%' requiere operandos enteros.");
                return ValueType::Invalido;
            }
            bin->inferredType = ValueType::Entero;
            return ValueType::Entero;
        }
        if (op == "<" || op == "<=" || op == ">" || op == ">=") {
            if (!isNum(lt) || !isNum(rt)) {
                addError(bin->linea, bin->columna, "Operador relacional '" + op + "' requiere numeros.");
                return ValueType::Invalido;
            }
            bin->inferredType = ValueType::Booleano;
            return ValueType::Booleano;
        }
        if (op == "==" || op == "!=") {
            if (lt == rt || (isNum(lt) && isNum(rt))) {
                bin->inferredType = ValueType::Booleano;
                return ValueType::Booleano;
            }
            addError(bin->linea, bin->columna, "Comparacion incompatible entre tipos distintos.");
            return ValueType::Invalido;
        }
        if (op == "&&" || op == "||") {
            if (lt != ValueType::Booleano || rt != ValueType::Booleano) {
                addError(bin->linea, bin->columna, "Operador logico '" + op + "' requiere booleanos.");
                return ValueType::Invalido;
            }
            bin->inferredType = ValueType::Booleano;
            return ValueType::Booleano;
        }
    }
    return ValueType::Invalido;
}

}  // namespace minic
