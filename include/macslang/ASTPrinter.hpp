#pragma once
#include "macslang/AST.hpp"
#include <iosfwd>

namespace macs {
// Visita a AST anotada pelo analisador semântico; não modifica o programa.
class ASTPrinter {
public:
    static void print(const Program& program, std::ostream& out);
};
} // namespace macs
