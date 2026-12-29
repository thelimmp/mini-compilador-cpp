#ifndef MINIC_AST_HPP
#define MINIC_AST_HPP

#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace minic {

enum class ValueType {
    Entero,
    Decimal,
    Cadena,
    Booleano,
    Invalido
};

const char* valueTypeName(ValueType type);
const char* cppTypeName(ValueType type);

using LiteralValue = std::variant<long long, double, std::string, bool>;

struct Expr {
    int linea = 1;
    int columna = 1;
    ValueType inferredType = ValueType::Invalido;

    virtual ~Expr() = default;
};

using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr : Expr {
    ValueType valueType = ValueType::Invalido;
    LiteralValue value;
};

struct VarExpr : Expr {
    std::string nombre;
};

struct UnaryExpr : Expr {
    std::string op;  // "-", "!"
    ExprPtr operand;
};

struct BinaryExpr : Expr {
    std::string op;  // "+", "-", "*", "/", "%", "==", "!=", "<", "<=", ">", ">=", "&&", "||"
    ExprPtr left;
    ExprPtr right;
};

struct Stmt {
    int linea = 1;
    int columna = 1;

    virtual ~Stmt() = default;
};

using StmtPtr = std::unique_ptr<Stmt>;

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
};

struct VarDeclStmt : Stmt {
    ValueType declType = ValueType::Invalido;
    std::string nombre;
    ExprPtr init;  // opcional
};

struct AssignStmt : Stmt {
    std::string nombre;
    ExprPtr value;
    ValueType varType = ValueType::Invalido;
};

struct PrintStmt : Stmt {
    std::vector<ExprPtr> args;
};

struct IfStmt : Stmt {
    ExprPtr condition;
    std::unique_ptr<BlockStmt> thenBranch;
    StmtPtr elseBranch;  // nullptr, IfStmt o BlockStmt
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    std::unique_ptr<BlockStmt> body;
};

struct BreakStmt : Stmt {};
struct ContinueStmt : Stmt {};

struct Program {
    std::vector<StmtPtr> statements;
};

std::string formatAST(const Program& program);

}  // namespace minic

#endif  // MINIC_AST_HPP
