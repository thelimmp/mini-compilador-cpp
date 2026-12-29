#include "lexer.hpp"

#include <cctype>
#include <sstream>
#include <unordered_map>

namespace minic {

std::string Diagnostic::format() const {
    std::ostringstream oss;
    oss << "[Linea " << linea << ", Col " << columna << "] Error " << fase << ": " << mensaje;
    return oss.str();
}

const char* tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::KwInicio: return "KW_INICIO";
        case TokenType::KwFin: return "KW_FIN";
        case TokenType::KwEntero: return "KW_ENTERO";
        case TokenType::KwDecimal: return "KW_DECIMAL";
        case TokenType::KwCadena: return "KW_CADENA";
        case TokenType::KwBooleano: return "KW_BOOLEANO";
        case TokenType::KwVerdadero: return "KW_VERDADERO";
        case TokenType::KwFalso: return "KW_FALSO";
        case TokenType::KwSi: return "KW_SI";
        case TokenType::KwSino: return "KW_SINO";
        case TokenType::KwMientras: return "KW_MIENTRAS";
        case TokenType::KwRomper: return "KW_ROMPER";
        case TokenType::KwContinuar: return "KW_CONTINUAR";
        case TokenType::KwVer: return "KW_VER";
        case TokenType::Ident: return "IDENT";
        case TokenType::IntLit: return "INT_LIT";
        case TokenType::DoubleLit: return "DOUBLE_LIT";
        case TokenType::StringLit: return "STRING_LIT";
        case TokenType::Plus: return "PLUS";
        case TokenType::Minus: return "MINUS";
        case TokenType::Star: return "STAR";
        case TokenType::Slash: return "SLASH";
        case TokenType::Percent: return "PERCENT";
        case TokenType::Assign: return "ASSIGN";
        case TokenType::Eq: return "EQ";
        case TokenType::Neq: return "NEQ";
        case TokenType::Lt: return "LT";
        case TokenType::Le: return "LE";
        case TokenType::Gt: return "GT";
        case TokenType::Ge: return "GE";
        case TokenType::And: return "AND";
        case TokenType::Or: return "OR";
        case TokenType::Not: return "NOT";
        case TokenType::LParen: return "LPAREN";
        case TokenType::RParen: return "RPAREN";
        case TokenType::LBrace: return "LBRACE";
        case TokenType::RBrace: return "RBRACE";
        case TokenType::Comma: return "COMMA";
        case TokenType::Semicolon: return "SEMICOLON";
        case TokenType::EndOfFile: return "EOF";
        case TokenType::Invalid: return "INVALID";
    }
    return "UNKNOWN";
}

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

char Lexer::peek(size_t offset) const {
    if (pos_ + offset >= source_.size()) return '\0';
    return source_[pos_ + offset];
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        ++line_;
        col_ = 1;
    } else {
        ++col_;
    }
    return c;
}

void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
        } else if (c == '/' && peek(1) == '*') {
            int startLine = line_;
            int startCol = col_;
            advance();
            advance();
            bool closed = false;
            while (!isAtEnd()) {
                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                    closed = true;
                    break;
                }
                advance();
            }
            if (!closed) {
                errors_.push_back({startLine, startCol, "lexico", "Comentario de bloque /* sin cerrar."});
            }
        } else {
            break;
        }
    }
}

Token Lexer::readNumber(int startLine, int startCol) {
    std::string lex;
    bool isDouble = false;

    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        lex.push_back(advance());
    }
    if (!isAtEnd() && peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
        isDouble = true;
        lex.push_back(advance());
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            lex.push_back(advance());
        }
    }
    if (!isAtEnd() && peek() == '.' && isDouble) {
        errors_.push_back({line_, col_, "lexico", "Numero decimal mal formado."});
        while (!isAtEnd() && (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.')) {
            lex.push_back(advance());
        }
        return {TokenType::Invalid, lex, startLine, startCol};
    }

    return {isDouble ? TokenType::DoubleLit : TokenType::IntLit, lex, startLine, startCol};
}

Token Lexer::readIdentifierOrKeyword(int startLine, int startCol) {
    static const std::unordered_map<std::string, TokenType> kKeywords = {
        {"inicio", TokenType::KwInicio},
        {"fin", TokenType::KwFin},
        {"entero", TokenType::KwEntero},
        {"decimal", TokenType::KwDecimal},
        {"cadena", TokenType::KwCadena},
        {"booleano", TokenType::KwBooleano},
        {"verdadero", TokenType::KwVerdadero},
        {"falso", TokenType::KwFalso},
        {"si", TokenType::KwSi},
        {"sino", TokenType::KwSino},
        {"mientras", TokenType::KwMientras},
        {"romper", TokenType::KwRomper},
        {"continuar", TokenType::KwContinuar},
        {"ver", TokenType::KwVer},
    };

    std::string lex;
    while (!isAtEnd()) {
        unsigned char uc = static_cast<unsigned char>(peek());
        if (std::isalnum(uc) || peek() == '_') {
            lex.push_back(advance());
        } else {
            break;
        }
    }

    auto it = kKeywords.find(lex);
    if (it != kKeywords.end()) {
        return {it->second, lex, startLine, startCol};
    }
    return {TokenType::Ident, lex, startLine, startCol};
}

Token Lexer::readString(int startLine, int startCol) {
    advance();  // '"' de apertura
    std::string value;
    bool closed = false;

    while (!isAtEnd()) {
        char c = advance();
        if (c == '"') {
            closed = true;
            break;
        }
        if (c == '\\') {
            if (isAtEnd()) break;
            char esc = advance();
            switch (esc) {
                case 'n': value.push_back('\n'); break;
                case 't': value.push_back('\t'); break;
                case 'r': value.push_back('\r'); break;
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                default:
                    errors_.push_back({line_, col_, "lexico",
                                       std::string("Secuencia de escape desconocida: \\") + esc});
                    value.push_back(esc);
                    break;
            }
        } else {
            if (c == '\n') {
                break;
            }
            value.push_back(c);
        }
    }

    if (!closed) {
        errors_.push_back({startLine, startCol, "lexico", "Cadena literal sin comilla de cierre."});
        return {TokenType::Invalid, value, startLine, startCol};
    }
    return {TokenType::StringLit, value, startLine, startCol};
}

LexResult Lexer::tokenize() {
    LexResult result;
    errors_.clear();

    while (true) {
        skipWhitespaceAndComments();
        if (isAtEnd()) break;

        int startLine = line_;
        int startCol = col_;
        char c = peek();
        unsigned char uc = static_cast<unsigned char>(c);

        if (std::isdigit(uc)) {
            result.tokens.push_back(readNumber(startLine, startCol));
            continue;
        }
        if (std::isalpha(uc) || c == '_') {
            result.tokens.push_back(readIdentifierOrKeyword(startLine, startCol));
            continue;
        }
        if (c == '"') {
            result.tokens.push_back(readString(startLine, startCol));
            continue;
        }

        advance();
        switch (c) {
            case '+': result.tokens.push_back({TokenType::Plus, "+", startLine, startCol}); break;
            case '-': result.tokens.push_back({TokenType::Minus, "-", startLine, startCol}); break;
            case '*': result.tokens.push_back({TokenType::Star, "*", startLine, startCol}); break;
            case '/': result.tokens.push_back({TokenType::Slash, "/", startLine, startCol}); break;
            case '%': result.tokens.push_back({TokenType::Percent, "%", startLine, startCol}); break;
            case '(': result.tokens.push_back({TokenType::LParen, "(", startLine, startCol}); break;
            case ')': result.tokens.push_back({TokenType::RParen, ")", startLine, startCol}); break;
            case '{': result.tokens.push_back({TokenType::LBrace, "{", startLine, startCol}); break;
            case '}': result.tokens.push_back({TokenType::RBrace, "}", startLine, startCol}); break;
            case ',': result.tokens.push_back({TokenType::Comma, ",", startLine, startCol}); break;
            case ';': result.tokens.push_back({TokenType::Semicolon, ";", startLine, startCol}); break;
            case '=':
                if (peek() == '=') {
                    advance();
                    result.tokens.push_back({TokenType::Eq, "==", startLine, startCol});
                } else {
                    result.tokens.push_back({TokenType::Assign, "=", startLine, startCol});
                }
                break;
            case '!':
                if (peek() == '=') {
                    advance();
                    result.tokens.push_back({TokenType::Neq, "!=", startLine, startCol});
                } else {
                    result.tokens.push_back({TokenType::Not, "!", startLine, startCol});
                }
                break;
            case '<':
                if (peek() == '=') {
                    advance();
                    result.tokens.push_back({TokenType::Le, "<=", startLine, startCol});
                } else {
                    result.tokens.push_back({TokenType::Lt, "<", startLine, startCol});
                }
                break;
            case '>':
                if (peek() == '=') {
                    advance();
                    result.tokens.push_back({TokenType::Ge, ">=", startLine, startCol});
                } else {
                    result.tokens.push_back({TokenType::Gt, ">", startLine, startCol});
                }
                break;
            case '&':
                if (peek() == '&') {
                    advance();
                    result.tokens.push_back({TokenType::And, "&&", startLine, startCol});
                } else {
                    errors_.push_back({startLine, startCol, "lexico", "Caracter '&' invalido. Usa '&&'."});
                }
                break;
            case '|':
                if (peek() == '|') {
                    advance();
                    result.tokens.push_back({TokenType::Or, "||", startLine, startCol});
                } else {
                    errors_.push_back({startLine, startCol, "lexico", "Caracter '|' invalido. Usa '||'."});
                }
                break;
            default:
                errors_.push_back({startLine, startCol, "lexico",
                                   std::string("Caracter no reconocido: '") + c + "'."});
                break;
        }
    }

    result.tokens.push_back({TokenType::EndOfFile, "", line_, col_});
    result.errors = std::move(errors_);
    return result;
}

}  // namespace minic
