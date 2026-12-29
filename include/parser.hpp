#ifndef MINIC_PARSER_HPP
#define MINIC_PARSER_HPP

#include "ast.hpp"
#include "lexer.hpp"

#include <vector>

namespace minic {

struct ParseResult {
    Program program;
    std::vector<Diagnostic> errors;
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);
    ParseResult parse();

private:
    const std::vector<Token>& tokens_;
    size_t current_ = 0;
    std::vector<Diagnostic> errors_;

    bool isAtEnd() const;
    const Token& peek() const;
    const Token& previous() const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    const Token& consume(TokenType type, const std::string& message);
    void reportError(const Token& tok, const std::string& message);
    void synchronize();

    StmtPtr parseStatement();
    StmtPtr parseVarDecl(ValueType declType);
    StmtPtr parseAssign();
    StmtPtr parsePrint();
    StmtPtr parseIf();
    StmtPtr parseWhile();
    std::unique_ptr<BlockStmt> parseBlock();

    ExprPtr parseExpression();
    ExprPtr parseLogicalOr();
    ExprPtr parseLogicalAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePrimary();
};

}  // namespace minic

#endif  // MINIC_PARSER_HPP
