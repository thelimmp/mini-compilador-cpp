#ifndef MINIC_TOKEN_HPP
#define MINIC_TOKEN_HPP

#include <string>

namespace minic {

enum class TokenType {
    // Palabras clave
    KwInicio,
    KwFin,
    KwEntero,
    KwDecimal,
    KwCadena,
    KwBooleano,
    KwVerdadero,
    KwFalso,
    KwSi,
    KwSino,
    KwMientras,
    KwRomper,
    KwContinuar,
    KwVer,

    // Identificadores y literales
    Ident,
    IntLit,
    DoubleLit,
    StringLit,

    // Operadores
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Assign,
    Eq,
    Neq,
    Lt,
    Le,
    Gt,
    Ge,
    And,
    Or,
    Not,

    // Delimitadores
    LParen,
    RParen,
    LBrace,
    RBrace,
    Comma,
    Semicolon,

    // Control
    EndOfFile,
    Invalid
};

struct Token {
    TokenType tipo = TokenType::Invalid;
    std::string lexema;
    int linea = 1;
    int columna = 1;
};

const char* tokenTypeName(TokenType type);

}  // namespace minic

#endif  // MINIC_TOKEN_HPP
