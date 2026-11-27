#pragma once
#include "macslang/Token.hpp"
#include <stdexcept>
#include <string>

namespace macs {
class CompileError : public std::runtime_error {
public:
    CompileError(const std::string& phase, const Token& token, const std::string& message)
        : std::runtime_error(phase + " [linha " + std::to_string(token.line) +
                             ", coluna " + std::to_string(token.column) + "]: " + message) {}
};
} // namespace macs
