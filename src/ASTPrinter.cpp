#include "macslang/ASTPrinter.hpp"
#include <ostream>

namespace macs {
namespace {
void pad(std::ostream& out, int depth) { for (int i = 0; i < depth; ++i) out << "  "; }
void expr(const Expr& e, std::ostream& out, int d) {
    pad(out, d);
    switch (e.kind) {
    case ExprKind::Literal: out << "Literal " << e.text; break;
    case ExprKind::Variable: out << "Variável " << e.text << " => " << e.cName; break;
    case ExprKind::Unary: out << "Unário " << e.text; break;
    case ExprKind::Binary: out << "Binário " << e.text; break;
    case ExprKind::Call: out << "Chamada " << e.text << " => " << e.cName; break;
    }
    out << " : " << typeName(e.type) << '\n';
    if (e.left) expr(*e.left, out, d + 1);
    if (e.right) expr(*e.right, out, d + 1);
    for (const auto& arg : e.arguments) expr(*arg, out, d + 1);
}
void stmt(const Stmt& s, std::ostream& out, int d) {
    pad(out, d);
    switch (s.kind) {
    case StmtKind::Block: out << "Bloco\n"; break;
    case StmtKind::VarDecl: out << "Declaração " << s.name << " => " << s.cName << " : " << typeName(s.declaredType) << '\n'; break;
    case StmtKind::Assign: out << "Atribuição " << s.name << " => " << s.cName << '\n'; break;
    case StmtKind::Print: out << "Print\n"; break;
    case StmtKind::Input: out << "Input " << s.name << " => " << s.cName << '\n'; break;
    case StmtKind::If: out << "If\n"; break;
    case StmtKind::While: out << "While\n"; break;
    case StmtKind::For: out << "For\n"; break;
    case StmtKind::Return: out << "Return\n"; break;
    case StmtKind::Call: out << "Chamada como comando\n"; break;
    }
    if (s.expression) expr(*s.expression, out, d + 1);
    if (s.condition) { pad(out, d + 1); out << "Condição\n"; expr(*s.condition, out, d + 2); }
    if (s.initializer) { pad(out, d + 1); out << "Inicializador\n"; stmt(*s.initializer, out, d + 2); }
    if (s.update) { pad(out, d + 1); out << "Atualização\n"; stmt(*s.update, out, d + 2); }
    if (s.thenBranch) stmt(*s.thenBranch, out, d + 1);
    if (s.elseBranch) { pad(out, d + 1); out << "Else\n"; stmt(*s.elseBranch, out, d + 2); }
    for (const auto& inner : s.statements) stmt(*inner, out, d + 1);
}
} // namespace
void ASTPrinter::print(const Program& p, std::ostream& out) {
    out << "Programa MACSLang (AST anotada)\n";
    for (const auto& f : p.functions) {
        out << "  Função " << f->name << " => " << f->cName << " : " << typeName(f->returnType) << '\n';
        for (const auto& par : f->params)
            out << "    Parâmetro " << par.name << " => " << par.cName << " : " << typeName(par.type) << '\n';
        stmt(*f->body, out, 2);
    }
    out << "  Main (comandos de nível superior)\n";
    for (const auto& s : p.mainStatements) stmt(*s, out, 2);
}
} // namespace macs
