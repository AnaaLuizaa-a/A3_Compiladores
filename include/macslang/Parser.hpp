#pragma once
#include "macslang/AST.hpp"
#include <vector>

namespace macs {
class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
    Program parse();
private:
    std::vector<Token> tokens_;
    size_t index_ = 0;
    const Token& current() const;
    const Token& previous() const;
    bool check(TokenType t) const;
    bool match(TokenType t);
    Token consume(TokenType t, const std::string& message);
    Type parseType();
    std::unique_ptr<Function> parseFunction();
    StmtPtr parseBlock();
    StmtPtr parseStatement();
    StmtPtr parseVarDecl();
    StmtPtr parseAssignment(bool withSemicolon = true);
    StmtPtr parseCallStatement();
    StmtPtr parseIf();
    StmtPtr parseWhile();
    StmtPtr parseFor();
    ExprPtr parseExpression();
    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePrimary();
    ExprPtr parseCall(Token identifier);
    ExprPtr binary(ExprPtr left, Token operation, ExprPtr right);
};
} // namespace macs
