#include "macslang/Parser.hpp"
#include "macslang/Diagnostic.hpp"
#include <utility>

namespace macs {
const Token& Parser::current() const { return tokens_.at(index_); }
const Token& Parser::previous() const { return tokens_.at(index_ - 1); }
bool Parser::check(TokenType t) const { return current().type == t; }
bool Parser::match(TokenType t) {
    if (!check(t)) return false;
    ++index_;
    return true;
}
Token Parser::consume(TokenType t, const std::string& message) {
    if (!check(t)) throw CompileError("sintática", current(), message + "; encontrado " + tokenTypeName(current().type));
    return tokens_[index_++];
}
Type Parser::parseType() {
    if (match(TokenType::KwInt)) return Type::Int;
    if (match(TokenType::KwFloat)) return Type::Float;
    if (match(TokenType::KwChar)) return Type::Char;
    if (match(TokenType::KwBool)) return Type::Bool;
    if (match(TokenType::KwString)) return Type::String;
    throw CompileError("sintática", current(), "esperado tipo int, float, char, bool ou string");
}
Program Parser::parse() {
    Program program;
    while (!check(TokenType::End)) {
        if (check(TokenType::KwFunc)) program.functions.push_back(parseFunction());
        else program.mainStatements.push_back(parseStatement());
    }
    return program;
}
std::unique_ptr<Function> Parser::parseFunction() {
    Token start = consume(TokenType::KwFunc, "esperado func");
    Token id = consume(TokenType::Identifier, "esperado nome da função");
    consume(TokenType::LParen, "esperado '(' após nome da função");
    auto f = std::make_unique<Function>();
    f->token = start;
    f->name = id.lexeme;
    if (!check(TokenType::RParen)) {
        do {
            Token param = consume(TokenType::Identifier, "esperado nome do parâmetro");
            consume(TokenType::Colon, "esperado ':' após parâmetro");
            f->params.push_back(Param{param, parseType(), param.lexeme, ""});
        } while (match(TokenType::Comma));
    }
    consume(TokenType::RParen, "esperado ')' após parâmetros");
    consume(TokenType::Colon, "esperado ':' antes do tipo de retorno");
    f->returnType = parseType();
    f->body = parseBlock();
    return f;
}
StmtPtr Parser::parseBlock() {
    Token start = consume(TokenType::LBrace, "esperado '{' para iniciar bloco");
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::Block; s->token = start;
    while (!check(TokenType::RBrace) && !check(TokenType::End)) s->statements.push_back(parseStatement());
    consume(TokenType::RBrace, "esperado '}' para terminar bloco");
    return s;
}
StmtPtr Parser::parseVarDecl() {
    Token start = consume(TokenType::KwVar, "esperado var");
    Token name = consume(TokenType::Identifier, "esperado nome da variável");
    consume(TokenType::Colon, "esperado ':' após variável");
    auto stmt = std::make_unique<Stmt>();
    stmt->kind = StmtKind::VarDecl; stmt->token = start;
    stmt->name = name.lexeme; stmt->declaredType = parseType();
    if (match(TokenType::Assign)) stmt->expression = parseExpression();
    consume(TokenType::Semicolon, "esperado ';' após declaração");
    return stmt;
}
StmtPtr Parser::parseAssignment(bool withSemicolon) {
    Token name = consume(TokenType::Identifier, "esperado variável de atribuição");
    consume(TokenType::Assign, "esperado '=' na atribuição");
    auto stmt = std::make_unique<Stmt>();
    stmt->kind = StmtKind::Assign; stmt->token = name; stmt->name = name.lexeme;
    stmt->expression = parseExpression();
    if (withSemicolon) consume(TokenType::Semicolon, "esperado ';' após atribuição");
    return stmt;
}
StmtPtr Parser::parseCallStatement() {
    Token name = consume(TokenType::Identifier, "esperado nome da função");
    auto stmt = std::make_unique<Stmt>();
    stmt->kind = StmtKind::Call; stmt->token = name;
    stmt->expression = parseCall(name);
    consume(TokenType::Semicolon, "esperado ';' após chamada de função");
    return stmt;
}
StmtPtr Parser::parseIf() {
    Token start = consume(TokenType::KwIf, "esperado if");
    consume(TokenType::LParen, "esperado '(' após if");
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::If; s->token = start;
    s->condition = parseExpression();
    consume(TokenType::RParen, "esperado ')' após condição");
    s->thenBranch = parseBlock();
    if (match(TokenType::KwElse)) s->elseBranch = parseBlock();
    return s;
}
StmtPtr Parser::parseWhile() {
    Token start = consume(TokenType::KwWhile, "esperado while");
    consume(TokenType::LParen, "esperado '(' após while");
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::While; s->token = start;
    s->condition = parseExpression();
    consume(TokenType::RParen, "esperado ')' após condição");
    s->thenBranch = parseBlock();
    return s;
}
StmtPtr Parser::parseFor() {
    Token start = consume(TokenType::KwFor, "esperado for");
    consume(TokenType::LParen, "esperado '(' após for");
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::For; s->token = start;
    if (check(TokenType::KwVar)) s->initializer = parseVarDecl();
    else if (check(TokenType::Identifier)) s->initializer = parseAssignment();
    else consume(TokenType::Semicolon, "esperado inicializador ou ';' em for");
    if (!check(TokenType::Semicolon)) s->condition = parseExpression();
    consume(TokenType::Semicolon, "esperado ';' após condição em for");
    if (!check(TokenType::RParen)) s->update = parseAssignment(false);
    consume(TokenType::RParen, "esperado ')' após for");
    s->thenBranch = parseBlock();
    return s;
}
StmtPtr Parser::parseStatement() {
    if (check(TokenType::LBrace)) return parseBlock();
    if (check(TokenType::KwVar)) return parseVarDecl();
    if (check(TokenType::KwIf)) return parseIf();
    if (check(TokenType::KwWhile)) return parseWhile();
    if (check(TokenType::KwFor)) return parseFor();
    if (match(TokenType::KwPrint)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Print; s->token = previous();
        consume(TokenType::LParen, "esperado '(' após print");
        s->expression = parseExpression();
        consume(TokenType::RParen, "esperado ')' após expressão de print");
        consume(TokenType::Semicolon, "esperado ';' após print");
        return s;
    }
    if (match(TokenType::KwInput)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Input; s->token = previous();
        consume(TokenType::LParen, "esperado '(' após input");
        s->name = consume(TokenType::Identifier, "input requer variável").lexeme;
        consume(TokenType::RParen, "esperado ')' após input");
        consume(TokenType::Semicolon, "esperado ';' após input");
        return s;
    }
    if (match(TokenType::KwReturn)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Return; s->token = previous();
        s->expression = parseExpression();
        consume(TokenType::Semicolon, "esperado ';' após return");
        return s;
    }
    if (check(TokenType::Identifier)) {
        if (index_ + 1 < tokens_.size() && tokens_[index_ + 1].type == TokenType::LParen) return parseCallStatement();
        return parseAssignment();
    }
    throw CompileError("sintática", current(), "início de comando inválido");
}
ExprPtr Parser::binary(ExprPtr lhs, Token op, ExprPtr rhs) {
    auto node = std::make_unique<Expr>();
    node->kind = ExprKind::Binary; node->token = op; node->text = op.lexeme;
    node->left = std::move(lhs); node->right = std::move(rhs);
    return node;
}
ExprPtr Parser::parseExpression() { return parseOr(); }
ExprPtr Parser::parseOr() {
    auto lhs = parseAnd();
    while (match(TokenType::Or)) { Token op = previous(); lhs = binary(std::move(lhs), op, parseAnd()); }
    return lhs;
}
ExprPtr Parser::parseAnd() {
    auto lhs = parseEquality();
    while (match(TokenType::And)) { Token op = previous(); lhs = binary(std::move(lhs), op, parseEquality()); }
    return lhs;
}
ExprPtr Parser::parseEquality() {
    auto lhs = parseComparison();
    while (check(TokenType::Equal) || check(TokenType::NotEqual)) {
        Token op = tokens_[index_++]; lhs = binary(std::move(lhs), op, parseComparison());
    }
    return lhs;
}
ExprPtr Parser::parseComparison() {
    auto lhs = parseTerm();
    while (check(TokenType::Less) || check(TokenType::LessEqual) ||
           check(TokenType::Greater) || check(TokenType::GreaterEqual)) {
        Token op = tokens_[index_++]; lhs = binary(std::move(lhs), op, parseTerm());
    }
    return lhs;
}
ExprPtr Parser::parseTerm() {
    auto lhs = parseFactor();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        Token op = tokens_[index_++]; lhs = binary(std::move(lhs), op, parseFactor());
    }
    return lhs;
}
ExprPtr Parser::parseFactor() {
    auto lhs = parseUnary();
    while (check(TokenType::Star) || check(TokenType::Slash) || check(TokenType::Percent)) {
        Token op = tokens_[index_++]; lhs = binary(std::move(lhs), op, parseUnary());
    }
    return lhs;
}
ExprPtr Parser::parseUnary() {
    if (check(TokenType::Not) || check(TokenType::Minus)) {
        Token op = tokens_[index_++];
        auto expr = std::make_unique<Expr>();
        expr->kind = ExprKind::Unary; expr->token = op; expr->text = op.lexeme;
        expr->right = parseUnary();
        return expr;
    }
    return parsePrimary();
}
ExprPtr Parser::parseCall(Token name) {
    auto expr = std::make_unique<Expr>();
    expr->kind = ExprKind::Call; expr->token = name; expr->text = name.lexeme;
    consume(TokenType::LParen, "esperado '(' na chamada");
    if (!check(TokenType::RParen)) {
        do { expr->arguments.push_back(parseExpression()); }
        while (match(TokenType::Comma));
    }
    consume(TokenType::RParen, "esperado ')' na chamada");
    return expr;
}
ExprPtr Parser::parsePrimary() {
    if (check(TokenType::Integer) || check(TokenType::Float) || check(TokenType::Character) ||
        check(TokenType::String) || check(TokenType::KwTrue) || check(TokenType::KwFalse)) {
        Token tok = tokens_[index_++];
        auto expr = std::make_unique<Expr>();
        expr->kind = ExprKind::Literal; expr->token = tok; expr->text = tok.lexeme;
        return expr;
    }
    if (match(TokenType::Identifier)) {
        Token tok = previous();
        if (check(TokenType::LParen)) return parseCall(tok);
        auto expr = std::make_unique<Expr>();
        expr->kind = ExprKind::Variable; expr->token = tok; expr->text = tok.lexeme;
        return expr;
    }
    if (match(TokenType::LParen)) {
        auto expr = parseExpression();
        consume(TokenType::RParen, "esperado ')' após expressão");
        return expr;
    }
    throw CompileError("sintática", current(), "expressão inválida");
}
} // namespace macs
