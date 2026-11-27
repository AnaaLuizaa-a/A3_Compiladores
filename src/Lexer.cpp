#include "macslang/Lexer.hpp"
#include "macslang/Diagnostic.hpp"
#include <cctype>
#include <unordered_map>

namespace macs {
std::string tokenTypeName(TokenType type) {
    switch (type) {
    case TokenType::End: return "EOF";
    case TokenType::Identifier: return "IDENTIFICADOR";
    case TokenType::Integer: return "LITERAL_INT";
    case TokenType::Float: return "LITERAL_FLOAT";
    case TokenType::Character: return "LITERAL_CHAR";
    case TokenType::String: return "LITERAL_STRING";
    case TokenType::KwVar: return "var";
    case TokenType::KwFunc: return "func";
    case TokenType::KwReturn: return "return";
    case TokenType::KwIf: return "if";
    case TokenType::KwElse: return "else";
    case TokenType::KwWhile: return "while";
    case TokenType::KwFor: return "for";
    case TokenType::KwPrint: return "print";
    case TokenType::KwInput: return "input";
    case TokenType::KwInt: return "int";
    case TokenType::KwFloat: return "float";
    case TokenType::KwChar: return "char";
    case TokenType::KwBool: return "bool";
    case TokenType::KwString: return "string";
    case TokenType::KwTrue: return "true";
    case TokenType::KwFalse: return "false";
    case TokenType::LParen: return "(";
    case TokenType::RParen: return ")";
    case TokenType::LBrace: return "{";
    case TokenType::RBrace: return "}";
    case TokenType::Colon: return ":";
    case TokenType::Semicolon: return ";";
    case TokenType::Comma: return ",";
    case TokenType::Plus: return "+";
    case TokenType::Minus: return "-";
    case TokenType::Star: return "*";
    case TokenType::Slash: return "/";
    case TokenType::Percent: return "%";
    case TokenType::Assign: return "=";
    case TokenType::Equal: return "==";
    case TokenType::NotEqual: return "!=";
    case TokenType::Less: return "<";
    case TokenType::LessEqual: return "<=";
    case TokenType::Greater: return ">";
    case TokenType::GreaterEqual: return ">=";
    case TokenType::And: return "&&";
    case TokenType::Or: return "||";
    case TokenType::Not: return "!";
    }
    return "DESCONHECIDO";
}

char Lexer::peek(size_t offset) const {
    return cursor_ + offset < source_.size() ? source_[cursor_ + offset] : '\0';
}
char Lexer::advance() {
    const char c = source_[cursor_++];
    if (c == '\n') { ++line_; column_ = 1; }
    else { ++column_; }
    return c;
}
bool Lexer::match(char c) {
    if (peek() != c) return false;
    advance();
    return true;
}

void Lexer::whitespaceAndComments() {
    for (;;) {
        if (peek() == ' ' || peek() == '\r' || peek() == '\t' || peek() == '\n') {
            advance();
        } else if (peek() == '/' && peek(1) == '/') {
            while (peek() != '\0' && peek() != '\n') advance();
        } else if (peek() == '/' && peek(1) == '*') {
            const Token start{TokenType::Slash, "/*", line_, column_};
            advance(); advance();
            while (peek() != '\0' && !(peek() == '*' && peek(1) == '/')) advance();
            if (peek() == '\0') throw CompileError("léxica", start, "comentário de bloco não terminado");
            advance(); advance();
        } else return;
    }
}

Token Lexer::next() {
    whitespaceAndComments();
    const int beginLine = line_, beginColumn = column_;
    const size_t begin = cursor_;
    const auto token = [&](TokenType t) {
        return Token{t, source_.substr(begin, cursor_ - begin), beginLine, beginColumn};
    };
    if (peek() == '\0') return Token{TokenType::End, "", beginLine, beginColumn};
    const unsigned char ch = static_cast<unsigned char>(peek());
    if (std::isalpha(ch) || ch == '_') {
        advance();
        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') advance();
        static const std::unordered_map<std::string, TokenType> keywords = {
            {"var", TokenType::KwVar}, {"func", TokenType::KwFunc},
            {"return", TokenType::KwReturn}, {"if", TokenType::KwIf},
            {"else", TokenType::KwElse}, {"while", TokenType::KwWhile},
            {"for", TokenType::KwFor}, {"print", TokenType::KwPrint},
            {"input", TokenType::KwInput}, {"int", TokenType::KwInt},
            {"float", TokenType::KwFloat}, {"char", TokenType::KwChar},
            {"bool", TokenType::KwBool}, {"string", TokenType::KwString},
            {"true", TokenType::KwTrue}, {"false", TokenType::KwFalse}
        };
        const auto it = keywords.find(source_.substr(begin, cursor_ - begin));
        return token(it == keywords.end() ? TokenType::Identifier : it->second);
    }
    if (std::isdigit(ch)) {
        while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
        if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
            advance();
            while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
            return token(TokenType::Float);
        }
        return token(TokenType::Integer);
    }
    if (peek() == '"' || peek() == '\'') {
        const char quote = advance();
        int charCount = 0;
        while (peek() != quote && peek() != '\0' && peek() != '\n') {
            if (peek() == '\\') {
                advance();
                if (peek() != 'n' && peek() != 't' && peek() != 'r' &&
                    peek() != '\\' && peek() != '"' && peek() != '\'') {
                    throw CompileError("léxica", token(TokenType::Character), "sequência de escape inválida");
                }
            } else if (quote == '\'' && (static_cast<unsigned char>(peek()) >= 128 ||
                                           static_cast<unsigned char>(peek()) < 32 || peek() == 127)) {
                throw CompileError("léxica", token(TokenType::Character),
                                   "char requer caractere ASCII imprimível ou escape válido");
            }
            advance();
            ++charCount;
        }
        if (peek() != quote) throw CompileError("léxica", token(TokenType::String), "literal não terminado");
        advance();
        if (quote == '\'' && charCount != 1)
            throw CompileError("léxica", token(TokenType::Character), "char requer exatamente um caractere");
        return token(quote == '"' ? TokenType::String : TokenType::Character);
    }
    const char c = advance();
    switch (c) {
    case '(': return token(TokenType::LParen);
    case ')': return token(TokenType::RParen);
    case '{': return token(TokenType::LBrace);
    case '}': return token(TokenType::RBrace);
    case ':': return token(TokenType::Colon);
    case ';': return token(TokenType::Semicolon);
    case ',': return token(TokenType::Comma);
    case '+': return token(TokenType::Plus);
    case '-': return token(TokenType::Minus);
    case '*': return token(TokenType::Star);
    case '/': return token(TokenType::Slash);
    case '%': return token(TokenType::Percent);
    case '=': return token(match('=') ? TokenType::Equal : TokenType::Assign);
    case '!': return token(match('=') ? TokenType::NotEqual : TokenType::Not);
    case '<': return token(match('=') ? TokenType::LessEqual : TokenType::Less);
    case '>': return token(match('=') ? TokenType::GreaterEqual : TokenType::Greater);
    case '&': if (match('&')) return token(TokenType::And); break;
    case '|': if (match('|')) return token(TokenType::Or); break;
    }
    throw CompileError("léxica", token(TokenType::End), "símbolo inesperado: '" + token(TokenType::End).lexeme + "'");
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> result;
    do { result.push_back(next()); } while (result.back().type != TokenType::End);
    return result;
}
} // namespace macs
