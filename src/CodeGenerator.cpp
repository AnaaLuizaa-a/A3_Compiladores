#include "macslang/CodeGenerator.hpp"
#include <stdexcept>

namespace macs {
std::string CodeGenerator::cType(Type t) {
    switch (t) {
    case Type::Int: return "int64_t";
    case Type::Float: return "double";
    case Type::Char: return "char";
    case Type::Bool: return "bool";
    case Type::String: return "const char *";
    default: throw std::logic_error("tipo não validado no backend");
    }
}
std::string CodeGenerator::suffix(Type t) {
    switch (t) {
    case Type::Int: return "int";
    case Type::Float: return "float";
    case Type::Char: return "char";
    case Type::Bool: return "bool";
    case Type::String: return "string";
    default: throw std::logic_error("tipo não validado");
    }
}
std::string CodeGenerator::defaultValue(Type t) {
    switch (t) {
    case Type::Int: return "0";
    case Type::Float: return "0.0";
    case Type::Char: return "'\\0'";
    case Type::Bool: return "false";
    case Type::String: return "\"\"";
    default: throw std::logic_error("tipo não validado");
    }
}
void CodeGenerator::line(const std::string& text) {
    out_ << std::string(indent_ * 4, ' ') << text << '\n';
}
std::string CodeGenerator::asString(const Expr& e) const {
    if (e.type == Type::String) return expression(e);
    return "macs_to_string_" + suffix(e.type) + "(" + expression(e) + ")";
}
std::string CodeGenerator::expression(const Expr& e) const {
    switch (e.kind) {
    case ExprKind::Literal:
        if (e.type == Type::Float && e.text.find('.') == std::string::npos) return e.text + ".0";
        return e.text;
    case ExprKind::Variable: return e.cName;
    case ExprKind::Unary: return "(" + e.text + expression(*e.right) + ")";
    case ExprKind::Binary:
        if (e.token.type == TokenType::Plus && e.type == Type::String)
            return "macs_concat(" + asString(*e.left) + ", " + asString(*e.right) + ")";
        if ((e.token.type == TokenType::Equal || e.token.type == TokenType::NotEqual) &&
            e.left->type == Type::String) {
            return "(strcmp(" + expression(*e.left) + ", " + expression(*e.right) + ") " +
                   (e.token.type == TokenType::Equal ? "==" : "!=") + " 0)";
        }
        return "(" + expression(*e.left) + " " + e.text + " " + expression(*e.right) + ")";
    case ExprKind::Call: {
        std::string result = e.cName + "(";
        for (size_t i = 0; i < e.arguments.size(); ++i) {
            if (i) result += ", ";
            result += expression(*e.arguments[i]);
        }
        return result + ")";
    }
    }
    throw std::logic_error("expressão desconhecida");
}
std::string CodeGenerator::inlineStatement(const Stmt& s) {
    if (s.kind == StmtKind::VarDecl)
        return cType(s.declaredType) + " " + s.cName + " = " +
               (s.expression ? expression(*s.expression) : defaultValue(s.declaredType));
    if (s.kind == StmtKind::Assign) return s.cName + " = " + expression(*s.expression);
    throw std::logic_error("comando inválido no cabeçalho de for");
}
void CodeGenerator::statement(const Stmt& s) {
    switch (s.kind) {
    case StmtKind::Block:
        line("{"); ++indent_;
        for (const auto& child : s.statements) statement(*child);
        --indent_; line("}");
        break;
    case StmtKind::VarDecl: case StmtKind::Assign:
        line(inlineStatement(s) + ";");
        break;
    case StmtKind::Print:
        line("macs_print_" + suffix(s.expression->type) + "(" + expression(*s.expression) + ");");
        break;
    case StmtKind::Input:
        line("macs_input_" + suffix(s.declaredType) + "(&" + s.cName + ");");
        break;
    case StmtKind::Return:
        line("return " + expression(*s.expression) + ";");
        break;
    case StmtKind::Call:
        line(expression(*s.expression) + ";");
        break;
    case StmtKind::If:
        line("if (" + expression(*s.condition) + ")");
        statement(*s.thenBranch);
        if (s.elseBranch) { line("else"); statement(*s.elseBranch); }
        break;
    case StmtKind::While:
        line("while (" + expression(*s.condition) + ")");
        statement(*s.thenBranch);
        break;
    case StmtKind::For:
        line("for (" + (s.initializer ? inlineStatement(*s.initializer) : "") + "; " +
             (s.condition ? expression(*s.condition) : "true") + "; " +
             (s.update ? inlineStatement(*s.update) : "") + ")");
        statement(*s.thenBranch);
        break;
    }
}
std::string CodeGenerator::signature(const Function& f) const {
    std::string s = cType(f.returnType) + " " + f.cName + "(";
    if (f.params.empty()) return s + "void)";
    for (size_t i = 0; i < f.params.size(); ++i) {
        if (i) s += ", ";
        s += cType(f.params[i].type) + " " + f.params[i].cName;
    }
    return s + ")";
}
void CodeGenerator::function(const Function& fn) {
    line(signature(fn));
    statement(*fn.body);
    line();
}
std::string CodeGenerator::generate(const Program& p) {
    out_.str(""); out_.clear(); indent_ = 0;
    line("/* Código intermediário C11 gerado por MACSLang. Não editar manualmente. */");
    line("#include \"macs_runtime.h\"");
    line();
    line("/* Protótipos: permitem recursão e chamadas antes da definição. */");
    for (const auto& fn : p.functions) line(signature(*fn) + ";");
    line();
    for (const auto& fn : p.functions) function(*fn);
    line("int main(void)");
    line("{"); ++indent_;
    line("macs_runtime_init();");
    for (const auto& stmt : p.mainStatements) statement(*stmt);
    line("return 0;");
    --indent_; line("}");
    return out_.str();
}
} // namespace macs
