#pragma once
#include "macslang/AST.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace macs {
class Semantic {
public:
    void analyze(Program& program);
private:
    struct VariableSymbol { Type type; std::string cName; };
    struct FunctionSymbol { Type returnType; std::vector<Type> params; std::string cName; };
    std::vector<std::unordered_map<std::string, VariableSymbol>> scopes_;
    std::unordered_map<std::string, FunctionSymbol> functions_;
    size_t nextVariable_ = 1, nextFunction_ = 1;
    bool insideFunction_ = false;
    Type expectedReturn_ = Type::Unknown;
    void pushScope();
    void popScope();
    VariableSymbol defineVariable(const Token& token, const std::string& name, Type type);
    VariableSymbol resolveVariable(const Token& token, const std::string& name) const;
    void statement(Stmt& stmt);
    Type expression(Expr& expr);
    bool definitelyReturns(const Stmt& stmt) const;
    void requireAssignable(const Token& token, Type dest, Type source);
    static bool numeric(Type type);
    static bool compatible(Type dest, Type source);
};
} // namespace macs
