#include "parser.hpp"

#include <stdexcept>

namespace minic {
namespace {

struct ParseAbort : std::runtime_error {
    ParseAbort() : std::runtime_error("parse abort") {}
};

}  // namespace

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

bool Parser::isAtEnd() const {
    return peek().tipo == TokenType::EndOfFile;
}

const Token& Parser::peek() const {
    return tokens_[current_];
}

const Token& Parser::previous() const {
    return tokens_[current_ - 1];
}

const Token& Parser::advance() {
    if (!isAtEnd()) ++current_;
    return previous();
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().tipo == type;
}

bool Parser::match(TokenType type) {
    if (!check(type)) return false;
    advance();
    return true;
}

void Parser::reportError(const Token& tok, const std::string& message) {
    errors_.push_back({tok.linea, tok.columna, "sintactico", message});
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    reportError(peek(), message);
    throw ParseAbort{};
}

void Parser::synchronize() {
    while (!isAtEnd()) {
        if (previous().tipo == TokenType::Semicolon) return;
        switch (peek().tipo) {
            case TokenType::KwEntero:
            case TokenType::KwDecimal:
            case TokenType::KwCadena:
            case TokenType::KwBooleano:
            case TokenType::KwSi:
            case TokenType::KwMientras:
            case TokenType::KwVer:
            case TokenType::KwRomper:
            case TokenType::KwContinuar:
            case TokenType::KwFin:
            case TokenType::RBrace:
                return;
            default:
                advance();
        }
    }
}

ParseResult Parser::parse() {
    ParseResult result;
    errors_.clear();

    try {
        consume(TokenType::KwInicio, "El programa debe iniciar con 'inicio'.");
    } catch (const ParseAbort&) {
        result.errors = std::move(errors_);
        return result;
    }

    while (!isAtEnd() && !check(TokenType::KwFin)) {
        try {
            if (auto stmt = parseStatement()) {
                result.program.statements.push_back(std::move(stmt));
            }
        } catch (const ParseAbort&) {
            synchronize();
        }
    }

    if (!match(TokenType::KwFin)) {
        reportError(peek(), "Se esperaba 'fin' para cerrar el programa.");
    } else if (!isAtEnd()) {
        reportError(peek(), "Tokens inesperados despues de 'fin'.");
    }

    result.errors = std::move(errors_);
    return result;
}

StmtPtr Parser::parseStatement() {
    if (match(TokenType::KwEntero)) return parseVarDecl(ValueType::Entero);
    if (match(TokenType::KwDecimal)) return parseVarDecl(ValueType::Decimal);
    if (match(TokenType::KwCadena)) return parseVarDecl(ValueType::Cadena);
    if (match(TokenType::KwBooleano)) return parseVarDecl(ValueType::Booleano);
    if (match(TokenType::KwVer)) return parsePrint();
    if (match(TokenType::KwSi)) return parseIf();
    if (match(TokenType::KwMientras)) return parseWhile();
    if (match(TokenType::KwRomper)) {
        Token kw = previous();
        consume(TokenType::Semicolon, "Se esperaba ';' despues de 'romper'.");
        auto s = std::make_unique<BreakStmt>();
        s->linea = kw.linea;
        s->columna = kw.columna;
        return s;
    }
    if (match(TokenType::KwContinuar)) {
        Token kw = previous();
        consume(TokenType::Semicolon, "Se esperaba ';' despues de 'continuar'.");
        auto s = std::make_unique<ContinueStmt>();
        s->linea = kw.linea;
        s->columna = kw.columna;
        return s;
    }
    if (check(TokenType::LBrace)) return parseBlock();
    if (check(TokenType::Ident)) return parseAssign();

    reportError(peek(), "Sentencia invalida o inesperada: '" + peek().lexema + "'.");
    advance();
    throw ParseAbort{};
}

StmtPtr Parser::parseVarDecl(ValueType declType) {
    Token kw = previous();
    Token name = consume(TokenType::Ident, "Se esperaba un nombre de variable.");

    auto stmt = std::make_unique<VarDeclStmt>();
    stmt->linea = kw.linea;
    stmt->columna = kw.columna;
    stmt->declType = declType;
    stmt->nombre = name.lexema;

    if (match(TokenType::Assign)) {
        stmt->init = parseExpression();
    }
    consume(TokenType::Semicolon, "Se esperaba ';' al final de la declaracion.");
    return stmt;
}

StmtPtr Parser::parseAssign() {
    Token name = consume(TokenType::Ident, "Se esperaba un identificador.");
    consume(TokenType::Assign, "Se esperaba '=' en la asignacion.");
    auto expr = parseExpression();
    consume(TokenType::Semicolon, "Se esperaba ';' al final de la asignacion.");

    auto stmt = std::make_unique<AssignStmt>();
    stmt->linea = name.linea;
    stmt->columna = name.columna;
    stmt->nombre = name.lexema;
    stmt->value = std::move(expr);
    return stmt;
}

StmtPtr Parser::parsePrint() {
    Token kw = previous();
    auto stmt = std::make_unique<PrintStmt>();
    stmt->linea = kw.linea;
    stmt->columna = kw.columna;

    stmt->args.push_back(parseExpression());
    while (match(TokenType::Comma)) {
        stmt->args.push_back(parseExpression());
    }
    consume(TokenType::Semicolon, "Se esperaba ';' al final de 'ver'.");
    return stmt;
}

StmtPtr Parser::parseIf() {
    Token kw = previous();
    auto stmt = std::make_unique<IfStmt>();
    stmt->linea = kw.linea;
    stmt->columna = kw.columna;

    consume(TokenType::LParen, "Se esperaba '(' despues de 'si'.");
    stmt->condition = parseExpression();
    consume(TokenType::RParen, "Se esperaba ')' despues de la condicion de 'si'.");
    stmt->thenBranch = parseBlock();

    if (match(TokenType::KwSino)) {
        if (match(TokenType::KwSi)) {
            stmt->elseBranch = parseIf();
        } else {
            stmt->elseBranch = parseBlock();
        }
    }
    return stmt;
}

StmtPtr Parser::parseWhile() {
    Token kw = previous();
    auto stmt = std::make_unique<WhileStmt>();
    stmt->linea = kw.linea;
    stmt->columna = kw.columna;

    consume(TokenType::LParen, "Se esperaba '(' despues de 'mientras'.");
    stmt->condition = parseExpression();
    consume(TokenType::RParen, "Se esperaba ')' despues de la condicion de 'mientras'.");
    stmt->body = parseBlock();
    return stmt;
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    Token open = consume(TokenType::LBrace, "Se esperaba '{' para iniciar un bloque.");
    auto block = std::make_unique<BlockStmt>();
    block->linea = open.linea;
    block->columna = open.columna;

    while (!isAtEnd() && !check(TokenType::RBrace)) {
        try {
            if (auto stmt = parseStatement()) {
                block->statements.push_back(std::move(stmt));
            }
        } catch (const ParseAbort&) {
            synchronize();
        }
    }

    consume(TokenType::RBrace, "Se esperaba '}' para cerrar el bloque.");
    return block;
}

ExprPtr Parser::parseExpression() {
    return parseLogicalOr();
}

ExprPtr Parser::parseLogicalOr() {
    auto expr = parseLogicalAnd();
    while (match(TokenType::Or)) {
        Token op = previous();
        auto right = parseLogicalAnd();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseLogicalAnd() {
    auto expr = parseEquality();
    while (match(TokenType::And)) {
        Token op = previous();
        auto right = parseEquality();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseEquality() {
    auto expr = parseComparison();
    while (match(TokenType::Eq) || match(TokenType::Neq)) {
        Token op = previous();
        auto right = parseComparison();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseComparison() {
    auto expr = parseTerm();
    while (match(TokenType::Lt) || match(TokenType::Le) ||
           match(TokenType::Gt) || match(TokenType::Ge)) {
        Token op = previous();
        auto right = parseTerm();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseTerm() {
    auto expr = parseFactor();
    while (match(TokenType::Plus) || match(TokenType::Minus)) {
        Token op = previous();
        auto right = parseFactor();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseFactor() {
    auto expr = parseUnary();
    while (match(TokenType::Star) || match(TokenType::Slash) || match(TokenType::Percent)) {
        Token op = previous();
        auto right = parseUnary();
        auto node = std::make_unique<BinaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

ExprPtr Parser::parseUnary() {
    if (match(TokenType::Not) || match(TokenType::Minus)) {
        Token op = previous();
        auto node = std::make_unique<UnaryExpr>();
        node->linea = op.linea;
        node->columna = op.columna;
        node->op = op.lexema;
        node->operand = parseUnary();
        return node;
    }
    return parsePrimary();
}

ExprPtr Parser::parsePrimary() {
    if (match(TokenType::IntLit)) {
        Token t = previous();
        auto node = std::make_unique<LiteralExpr>();
        node->linea = t.linea;
        node->columna = t.columna;
        node->valueType = ValueType::Entero;
        node->value = std::stoll(t.lexema);
        return node;
    }
    if (match(TokenType::DoubleLit)) {
        Token t = previous();
        auto node = std::make_unique<LiteralExpr>();
        node->linea = t.linea;
        node->columna = t.columna;
        node->valueType = ValueType::Decimal;
        node->value = std::stod(t.lexema);
        return node;
    }
    if (match(TokenType::StringLit)) {
        Token t = previous();
        auto node = std::make_unique<LiteralExpr>();
        node->linea = t.linea;
        node->columna = t.columna;
        node->valueType = ValueType::Cadena;
        node->value = t.lexema;
        return node;
    }
    if (match(TokenType::KwVerdadero) || match(TokenType::KwFalso)) {
        Token t = previous();
        auto node = std::make_unique<LiteralExpr>();
        node->linea = t.linea;
        node->columna = t.columna;
        node->valueType = ValueType::Booleano;
        node->value = (t.tipo == TokenType::KwVerdadero);
        return node;
    }
    if (match(TokenType::Ident)) {
        Token t = previous();
        auto node = std::make_unique<VarExpr>();
        node->linea = t.linea;
        node->columna = t.columna;
        node->nombre = t.lexema;
        return node;
    }
    if (match(TokenType::LParen)) {
        auto expr = parseExpression();
        consume(TokenType::RParen, "Se esperaba ')' para cerrar la expresion.");
        return expr;
    }

    reportError(peek(), "Se esperaba una expresion, se encontro '" + peek().lexema + "'.");
    throw ParseAbort{};
}

}  // namespace minic
