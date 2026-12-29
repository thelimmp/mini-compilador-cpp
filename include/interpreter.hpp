#ifndef MINIC_INTERPRETER_HPP
#define MINIC_INTERPRETER_HPP

#include "ast.hpp"
#include "lexer.hpp"

#include <iosfwd>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace minic {

struct RuntimeValue {
    ValueType type = ValueType::Invalido;
    std::variant<long long, double, std::string, bool> data;

    double asDouble() const;
    std::string toString() const;
};

struct RunResult {
    bool ok = true;
    std::string error;
    long long stepsExecuted = 0;
};

class Interpreter {
public:
    explicit Interpreter(std::ostream& out, long long maxSteps = 1000000);
    RunResult execute(const Program& program);

private:
    std::ostream& out_;
    long long maxSteps_;
    long long steps_ = 0;
    std::vector<std::unordered_map<std::string, RuntimeValue>> scopes_;

    void pushScope();
    void popScope();
    void step(int line, int col);
    void declareVar(const std::string& name, RuntimeValue val);
    void assignVar(const std::string& name, RuntimeValue val, int line, int col);
    RuntimeValue getVar(const std::string& name, int line, int col) const;

    void execStmt(const Stmt& stmt);
    void execBlock(const BlockStmt& block);
    RuntimeValue evalExpr(const Expr& expr);
    RuntimeValue defaultValue(ValueType type) const;
};

}  // namespace minic

#endif  // MINIC_INTERPRETER_HPP
