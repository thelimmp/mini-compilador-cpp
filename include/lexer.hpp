#ifndef MINIC_LEXER_HPP
#define MINIC_LEXER_HPP

#include "token.hpp"

#include <string>
#include <vector>

namespace minic {

struct Diagnostic {
    int linea = 1;
    int columna = 1;
    std::string fase;
    std::string mensaje;

    std::string format() const;
};

struct LexResult {
    std::vector<Token> tokens;
    std::vector<Diagnostic> errors;
};

class Lexer {
public:
    explicit Lexer(std::string source);
    LexResult tokenize();

private:
    std::string source_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;
    std::vector<Diagnostic> errors_;

    bool isAtEnd() const;
    char peek(size_t offset = 0) const;
    char advance();
    void skipWhitespaceAndComments();
    Token readNumber(int startLine, int startCol);
    Token readIdentifierOrKeyword(int startLine, int startCol);
    Token readString(int startLine, int startCol);
};

}  // namespace minic

#endif  // MINIC_LEXER_HPP
