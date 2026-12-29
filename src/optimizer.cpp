#include "optimizer.hpp"

#include <cmath>

namespace minic {
namespace {

bool isIntZero(const Expr& e) {
    auto* lit = dynamic_cast<const LiteralExpr*>(&e);
    if (!lit) return false;
    if (auto* iv = std::get_if<long long>(&lit->value)) return *iv == 0;
    if (auto* dv = std::get_if<double>(&lit->value)) return std::fabs(*dv) == 0.0;
    return false;
}

bool isOne(const Expr& e) {
    auto* lit = dynamic_cast<const LiteralExpr*>(&e);
    if (!lit) return false;
    if (auto* iv = std::get_if<long long>(&lit->value)) return *iv == 1;
    if (auto* dv = std::get_if<double>(&lit->value)) return *dv == 1.0;
    return false;
}

bool getBoolLit(const Expr& e, bool& out) {
    auto* lit = dynamic_cast<const LiteralExpr*>(&e);
    if (!lit || lit->valueType != ValueType::Booleano) return false;
    out = std::get<bool>(lit->value);
    return true;
}

bool isNumericLit(const LiteralExpr& lit) {
    return lit.valueType == ValueType::Entero || lit.valueType == ValueType::Decimal;
}

double numericAsDouble(const LiteralExpr& lit) {
    if (lit.valueType == ValueType::Entero) {
        return static_cast<double>(std::get<long long>(lit.value));
    }
    return std::get<double>(lit.value);
}

ExprPtr makeBoolLit(bool val, int line, int col) {
    auto node = std::make_unique<LiteralExpr>();
    node->linea = line;
    node->columna = col;
    node->valueType = ValueType::Booleano;
    node->inferredType = ValueType::Booleano;
    node->value = val;
    return node;
}

ExprPtr makeIntLit(long long val, int line, int col) {
    auto node = std::make_unique<LiteralExpr>();
    node->linea = line;
    node->columna = col;
    node->valueType = ValueType::Entero;
    node->inferredType = ValueType::Entero;
    node->value = val;
    return node;
}

ExprPtr makeDoubleLit(double val, int line, int col) {
    auto node = std::make_unique<LiteralExpr>();
    node->linea = line;
    node->columna = col;
    node->valueType = ValueType::Decimal;
    node->inferredType = ValueType::Decimal;
    node->value = val;
    return node;
}

ExprPtr makeStrLit(const std::string& val, int line, int col) {
    auto node = std::make_unique<LiteralExpr>();
    node->linea = line;
    node->columna = col;
    node->valueType = ValueType::Cadena;
    node->inferredType = ValueType::Cadena;
    node->value = val;
    return node;
}

}  // namespace

OptStats Optimizer::optimize(Program& program) {
    stats_ = OptStats{};
    optimizeStmtList(program.statements);
    return stats_;
}

ExprPtr Optimizer::optimizeExpr(ExprPtr expr) {
    if (!expr) return nullptr;

    if (auto* un = dynamic_cast<UnaryExpr*>(expr.get())) {
        un->operand = optimizeExpr(std::move(un->operand));
        if (auto* lit = dynamic_cast<LiteralExpr*>(un->operand.get())) {
            if (un->op == "-" && lit->valueType == ValueType::Entero) {
                ++stats_.constantFoldings;
                return makeIntLit(-std::get<long long>(lit->value), expr->linea, expr->columna);
            }
            if (un->op == "-" && lit->valueType == ValueType::Decimal) {
                ++stats_.constantFoldings;
                return makeDoubleLit(-std::get<double>(lit->value), expr->linea, expr->columna);
            }
            if (un->op == "!" && lit->valueType == ValueType::Booleano) {
                ++stats_.constantFoldings;
                return makeBoolLit(!std::get<bool>(lit->value), expr->linea, expr->columna);
            }
        }
        return expr;
    }

    if (auto* bin = dynamic_cast<BinaryExpr*>(expr.get())) {
        bin->left = optimizeExpr(std::move(bin->left));
        bin->right = optimizeExpr(std::move(bin->right));
        const std::string& op = bin->op;

        auto* lLit = dynamic_cast<LiteralExpr*>(bin->left.get());
        auto* rLit = dynamic_cast<LiteralExpr*>(bin->right.get());

        // 1. Plegado de constantes (Constant Folding)
        if (lLit && rLit) {
            if (op == "+" && lLit->valueType == ValueType::Cadena && rLit->valueType == ValueType::Cadena) {
                ++stats_.constantFoldings;
                return makeStrLit(
                    std::get<std::string>(lLit->value) + std::get<std::string>(rLit->value),
                    expr->linea, expr->columna);
            }
            if (isNumericLit(*lLit) && isNumericLit(*rLit)) {
                bool bothInt = (lLit->valueType == ValueType::Entero && rLit->valueType == ValueType::Entero);
                if (op == "+") {
                    ++stats_.constantFoldings;
                    return bothInt ? makeIntLit(std::get<long long>(lLit->value) + std::get<long long>(rLit->value), expr->linea, expr->columna)
                                   : makeDoubleLit(numericAsDouble(*lLit) + numericAsDouble(*rLit), expr->linea, expr->columna);
                }
                if (op == "-") {
                    ++stats_.constantFoldings;
                    return bothInt ? makeIntLit(std::get<long long>(lLit->value) - std::get<long long>(rLit->value), expr->linea, expr->columna)
                                   : makeDoubleLit(numericAsDouble(*lLit) - numericAsDouble(*rLit), expr->linea, expr->columna);
                }
                if (op == "*") {
                    ++stats_.constantFoldings;
                    return bothInt ? makeIntLit(std::get<long long>(lLit->value) * std::get<long long>(rLit->value), expr->linea, expr->columna)
                                   : makeDoubleLit(numericAsDouble(*lLit) * numericAsDouble(*rLit), expr->linea, expr->columna);
                }
                if (op == "/") {
                    if (isIntZero(*rLit)) {
                        return expr;  // Dejar para error en tiempo de ejecución
                    }
                    ++stats_.constantFoldings;
                    return bothInt ? makeIntLit(std::get<long long>(lLit->value) / std::get<long long>(rLit->value), expr->linea, expr->columna)
                                   : makeDoubleLit(numericAsDouble(*lLit) / numericAsDouble(*rLit), expr->linea, expr->columna);
                }
                if (op == "%" && bothInt) {
                    long long rv = std::get<long long>(rLit->value);
                    if (rv == 0) return expr;
                    ++stats_.constantFoldings;
                    return makeIntLit(std::get<long long>(lLit->value) % rv, expr->linea, expr->columna);
                }
                double ld = numericAsDouble(*lLit);
                double rd = numericAsDouble(*rLit);
                if (op == "==") { ++stats_.constantFoldings; return makeBoolLit(ld == rd, expr->linea, expr->columna); }
                if (op == "!=") { ++stats_.constantFoldings; return makeBoolLit(ld != rd, expr->linea, expr->columna); }
                if (op == "<")  { ++stats_.constantFoldings; return makeBoolLit(ld < rd, expr->linea, expr->columna); }
                if (op == "<=") { ++stats_.constantFoldings; return makeBoolLit(ld <= rd, expr->linea, expr->columna); }
                if (op == ">")  { ++stats_.constantFoldings; return makeBoolLit(ld > rd, expr->linea, expr->columna); }
                if (op == ">=") { ++stats_.constantFoldings; return makeBoolLit(ld >= rd, expr->linea, expr->columna); }
            }
            if (lLit->valueType == ValueType::Booleano && rLit->valueType == ValueType::Booleano) {
                bool lb = std::get<bool>(lLit->value);
                bool rb = std::get<bool>(rLit->value);
                if (op == "&&") { ++stats_.constantFoldings; return makeBoolLit(lb && rb, expr->linea, expr->columna); }
                if (op == "||") { ++stats_.constantFoldings; return makeBoolLit(lb || rb, expr->linea, expr->columna); }
                if (op == "==") { ++stats_.constantFoldings; return makeBoolLit(lb == rb, expr->linea, expr->columna); }
                if (op == "!=") { ++stats_.constantFoldings; return makeBoolLit(lb != rb, expr->linea, expr->columna); }
            }
            if (lLit->valueType == ValueType::Cadena && rLit->valueType == ValueType::Cadena) {
                const auto& ls = std::get<std::string>(lLit->value);
                const auto& rs = std::get<std::string>(rLit->value);
                if (op == "==") { ++stats_.constantFoldings; return makeBoolLit(ls == rs, expr->linea, expr->columna); }
                if (op == "!=") { ++stats_.constantFoldings; return makeBoolLit(ls != rs, expr->linea, expr->columna); }
            }
        }

        // 2. Simplificaciones algebraicas seguras (preservando tipo)
        if (op == "+") {
            if (isIntZero(*bin->right) && bin->left->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
            if (isIntZero(*bin->left) && bin->right->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->right);
            }
        } else if (op == "-") {
            if (isIntZero(*bin->right) && bin->left->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
        } else if (op == "*") {
            if (isOne(*bin->right) && bin->left->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
            if (isOne(*bin->left) && bin->right->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->right);
            }
            if (isIntZero(*bin->left) || isIntZero(*bin->right)) {
                ++stats_.algebraicSimplifications;
                return (expr->inferredType == ValueType::Decimal)
                           ? makeDoubleLit(0.0, expr->linea, expr->columna)
                           : makeIntLit(0, expr->linea, expr->columna);
            }
        } else if (op == "/") {
            if (isOne(*bin->right) && bin->left->inferredType == expr->inferredType) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
        } else if (op == "&&") {
            bool b = false;
            if (getBoolLit(*bin->left, b)) {
                ++stats_.algebraicSimplifications;
                return b ? std::move(bin->right) : makeBoolLit(false, expr->linea, expr->columna);
            }
            if (getBoolLit(*bin->right, b) && b) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
        } else if (op == "||") {
            bool b = false;
            if (getBoolLit(*bin->left, b)) {
                ++stats_.algebraicSimplifications;
                return b ? makeBoolLit(true, expr->linea, expr->columna) : std::move(bin->right);
            }
            if (getBoolLit(*bin->right, b) && !b) {
                ++stats_.algebraicSimplifications;
                return std::move(bin->left);
            }
        }
    }

    return expr;
}

void Optimizer::optimizeBlock(BlockStmt& block) {
    optimizeStmtList(block.statements);
}

void Optimizer::optimizeStmtList(std::vector<StmtPtr>& list) {
    std::vector<StmtPtr> out;
    out.reserve(list.size());
    bool terminated = false;

    for (auto& stmt : list) {
        if (terminated) {
            ++stats_.unreachableStmtsEliminated;
            continue;
        }

        if (auto* decl = dynamic_cast<VarDeclStmt*>(stmt.get())) {
            if (decl->init) {
                decl->init = optimizeExpr(std::move(decl->init));
            }
            out.push_back(std::move(stmt));
        } else if (auto* asg = dynamic_cast<AssignStmt*>(stmt.get())) {
            asg->value = optimizeExpr(std::move(asg->value));
            out.push_back(std::move(stmt));
        } else if (auto* pr = dynamic_cast<PrintStmt*>(stmt.get())) {
            for (auto& arg : pr->args) {
                arg = optimizeExpr(std::move(arg));
            }
            out.push_back(std::move(stmt));
        } else if (auto* blk = dynamic_cast<BlockStmt*>(stmt.get())) {
            optimizeBlock(*blk);
            out.push_back(std::move(stmt));
        } else if (auto* ifs = dynamic_cast<IfStmt*>(stmt.get())) {
            ifs->condition = optimizeExpr(std::move(ifs->condition));
            optimizeBlock(*ifs->thenBranch);
            if (ifs->elseBranch) {
                if (auto* eb = dynamic_cast<BlockStmt*>(ifs->elseBranch.get())) {
                    optimizeBlock(*eb);
                } else {
                    std::vector<StmtPtr> tmp;
                    tmp.push_back(std::move(ifs->elseBranch));
                    optimizeStmtList(tmp);
                    if (!tmp.empty()) ifs->elseBranch = std::move(tmp.front());
                }
            }

            bool condVal = false;
            if (getBoolLit(*ifs->condition, condVal)) {
                ++stats_.deadBranchesEliminated;
                if (condVal) {
                    out.push_back(std::move(ifs->thenBranch));
                } else if (ifs->elseBranch) {
                    out.push_back(std::move(ifs->elseBranch));
                }
                continue;
            }
            out.push_back(std::move(stmt));
        } else if (auto* wh = dynamic_cast<WhileStmt*>(stmt.get())) {
            wh->condition = optimizeExpr(std::move(wh->condition));
            optimizeBlock(*wh->body);
            bool condVal = false;
            if (getBoolLit(*wh->condition, condVal) && !condVal) {
                ++stats_.deadBranchesEliminated;
                continue;
            }
            out.push_back(std::move(stmt));
        } else if (dynamic_cast<BreakStmt*>(stmt.get()) || dynamic_cast<ContinueStmt*>(stmt.get())) {
            out.push_back(std::move(stmt));
            terminated = true;
        } else {
            out.push_back(std::move(stmt));
        }
    }

    list = std::move(out);
}

}  // namespace minic
