#pragma once
#include "macslang/AST.hpp"
#include <sstream>
#include <string>

namespace macs {
class CodeGenerator {
public:
    std::string generate(const Program& program);
private:
    std::ostringstream out_;
    int indent_ = 0;
    void line(const std::string& text = "");
    void statement(const Stmt& stmt);
    std::string inlineStatement(const Stmt& stmt);
    std::string expression(const Expr& expr) const;
    std::string asString(const Expr& expr) const;
    static std::string cType(Type type);
    static std::string suffix(Type type);
    static std::string defaultValue(Type type);
    void function(const Function& fn);
    std::string signature(const Function& fn) const;
};
} // namespace macs
