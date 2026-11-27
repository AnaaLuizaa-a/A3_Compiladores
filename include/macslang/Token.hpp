#pragma once
#include <string>

namespace macs {

enum class TokenType {
    End, Identifier, Integer, Float, Character, String,
    KwVar, KwFunc, KwReturn, KwIf, KwElse, KwWhile, KwFor,
    KwPrint, KwInput, KwInt, KwFloat, KwChar, KwBool, KwString,
    KwTrue, KwFalse,
    LParen, RParen, LBrace, RBrace, Colon, Semicolon, Comma,
    Plus, Minus, Star, Slash, Percent, Assign,
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    And, Or, Not
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

std::string tokenTypeName(TokenType type);
} // namespace macs
