#pragma once
#include "macslang/Token.hpp"
#include <string>
#include <vector>

namespace macs {
class Lexer {
public:
    explicit Lexer(std::string source) : source_(std::move(source)) {}
    std::vector<Token> tokenize();
private:
    std::string source_;
    size_t cursor_ = 0;
    int line_ = 1, column_ = 1;
    char peek(size_t offset = 0) const;
    char advance();
    bool match(char ch);
    void whitespaceAndComments();
    Token next();
};
} // namespace macs
