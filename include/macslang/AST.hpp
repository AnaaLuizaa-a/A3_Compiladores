#pragma once
#include "macslang/Token.hpp"
#include <memory>
#include <string>
#include <vector>

namespace macs {
enum class Type { Int, Float, Char, Bool, String, Unknown };
inline std::string typeName(Type type) {
    switch (type) {
    case Type::Int: return "int";
    case Type::Float: return "float";
    case Type::Char: return "char";
    case Type::Bool: return "bool";
    case Type::String: return "string";
    default: return "desconhecido";
    }
}
enum class ExprKind { Literal, Variable, Unary, Binary, Call };
struct Expr {
    ExprKind kind;
    Token token;
    Type type = Type::Unknown;  // preenchido pelo analisador semântico
    std::string text;          // lexema, identificador ou operador
    std::string cName;         // identificador validado e renomeado
    std::unique_ptr<Expr> left, right;
    std::vector<std::unique_ptr<Expr>> arguments;
};
using ExprPtr = std::unique_ptr<Expr>;

enum class StmtKind { VarDecl, Assign, Print, Input, If, While, For, Return, Block, Call };
struct Stmt {
    StmtKind kind;
    Token token;
    std::string name, cName;
    Type declaredType = Type::Unknown;
    ExprPtr expression, condition;
    std::unique_ptr<Stmt> initializer, update, thenBranch, elseBranch;
    std::vector<std::unique_ptr<Stmt>> statements; // Block
};
using StmtPtr = std::unique_ptr<Stmt>;
struct Param {
    Token token;
    Type type;
    std::string name, cName;
};
struct Function {
    Token token;
    std::string name, cName;
    Type returnType;
    std::vector<Param> params;
    StmtPtr body;
};
struct Program {
    std::vector<std::unique_ptr<Function>> functions;
    std::vector<StmtPtr> mainStatements;
};
} // namespace macs
