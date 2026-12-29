#ifndef MINIC_SEMANTIC_HPP
#define MINIC_SEMANTIC_HPP

#include "ast.hpp"
#include "lexer.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace minic {

struct SemanticResult {
    std::vector<Diagnostic> errors;
};

class SemanticAnalyzer {
public:
    SemanticResult analyze(Program& program);

private:
    std::vector<std::unordered_map<std::string, ValueType>> scopes_;
    std::vector<Diagnostic> errors_;
    int loopDepth_ = 0;

    void pushScope();
    void popScope();
    bool declare(const std::string& name, ValueType type, int line, int col);
    ValueType lookup(const std::string& name) const;
    void addError(int line, int col, const std::string& msg);

    void checkStmt(Stmt& stmt);
    void checkBlock(BlockStmt& block);
    ValueType checkExpr(Expr& expr);
    bool isAssignable(ValueType target, ValueType source) const;
};

}  // namespace minic

#endif  // MINIC_SEMANTIC_HPP
