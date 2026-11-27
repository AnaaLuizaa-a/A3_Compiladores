#include "macslang/Semantic.hpp"
#include "macslang/Diagnostic.hpp"
#include <limits>
#include <stdexcept>

namespace macs {
void Semantic::pushScope() { scopes_.emplace_back(); }
void Semantic::popScope() { scopes_.pop_back(); }
bool Semantic::numeric(Type t) { return t == Type::Int || t == Type::Float; }
bool Semantic::compatible(Type target, Type origin) {
    return target == origin || (target == Type::Float && origin == Type::Int);
}
void Semantic::requireAssignable(const Token& tok, Type dest, Type source) {
    if (!compatible(dest, source))
        throw CompileError("semântica", tok, "não é possível atribuir " + typeName(source) + " a " + typeName(dest));
}
Semantic::VariableSymbol Semantic::defineVariable(const Token& token, const std::string& name, Type type) {
    auto& current = scopes_.back();
    if (current.count(name)) throw CompileError("semântica", token, "variável já declarada neste escopo: '" + name + "'");
    VariableSymbol symbol{type, "macs_v_" + std::to_string(nextVariable_++)};
    current.emplace(name, symbol);
    return symbol;
}
Semantic::VariableSymbol Semantic::resolveVariable(const Token& token, const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return found->second;
    }
    throw CompileError("semântica", token, "variável não declarada: '" + name + "'");
}
void Semantic::analyze(Program& program) {
    // PASSAGEM 1: assinaturas de todas as funções (inclui recursão e chamadas antecipadas).
    for (auto& fn : program.functions) {
        if (functions_.count(fn->name))
            throw CompileError("semântica", fn->token, "função duplicada: '" + fn->name + "'");
        FunctionSymbol sig{fn->returnType, {}, "macs_fn_" + std::to_string(nextFunction_++)};
        for (const auto& p : fn->params) sig.params.push_back(p.type);
        fn->cName = sig.cName;
        functions_.emplace(fn->name, std::move(sig));
    }
    // PASSAGEM 2: corpo de cada função com escopo próprio.
    for (auto& fn : program.functions) {
        insideFunction_ = true;
        expectedReturn_ = fn->returnType;
        pushScope();
        for (auto& p : fn->params) p.cName = defineVariable(p.token, p.name, p.type).cName;
        statement(*fn->body);
        if (!definitelyReturns(*fn->body))
            throw CompileError("semântica", fn->token, "nem todos os caminhos retornam valor na função '" + fn->name + "'");
        popScope();
    }
    // PASSAGEM 3: comandos de nível superior são o corpo do main(), não variáveis globais.
    insideFunction_ = false;
    expectedReturn_ = Type::Unknown;
    pushScope();
    for (auto& stmt : program.mainStatements) statement(*stmt);
    popScope();
}

Type Semantic::expression(Expr& e) {
    switch (e.kind) {
    case ExprKind::Literal:
        switch (e.token.type) {
        case TokenType::Integer:
            // stoll evita literais inteiros fora da faixa de 64 bits.
            try { size_t pos = 0; (void)std::stoll(e.text, &pos, 10); if (pos != e.text.size()) throw std::out_of_range("literal"); }
            catch (const std::exception&) { throw CompileError("semântica", e.token, "literal int excede 64 bits"); }
            return e.type = Type::Int;
        case TokenType::Float:
            try { size_t pos = 0; (void)std::stod(e.text, &pos); if (pos != e.text.size()) throw std::out_of_range("literal"); }
            catch (const std::exception&) { throw CompileError("semântica", e.token, "literal float inválido ou fora da faixa"); }
            return e.type = Type::Float;
        case TokenType::Character: return e.type = Type::Char;
        case TokenType::String: return e.type = Type::String;
        case TokenType::KwTrue:
        case TokenType::KwFalse: return e.type = Type::Bool;
        default: break;
        }
        break;
    case ExprKind::Variable: {
        const auto symbol = resolveVariable(e.token, e.text);
        e.cName = symbol.cName;
        return e.type = symbol.type;
    }
    case ExprKind::Call: {
        auto it = functions_.find(e.text);
        if (it == functions_.end()) throw CompileError("semântica", e.token, "função não declarada: '" + e.text + "'");
        const auto& sig = it->second;
        if (e.arguments.size() != sig.params.size())
            throw CompileError("semântica", e.token, "quantidade incorreta de argumentos em '" + e.text +
                               "': esperado " + std::to_string(sig.params.size()) +
                               ", recebido " + std::to_string(e.arguments.size()));
        for (size_t i = 0; i < e.arguments.size(); ++i)
            requireAssignable(e.arguments[i]->token, sig.params[i], expression(*e.arguments[i]));
        e.cName = sig.cName;
        return e.type = sig.returnType;
    }
    case ExprKind::Unary: {
        const Type right = expression(*e.right);
        if (e.token.type == TokenType::Not && right == Type::Bool) return e.type = Type::Bool;
        if (e.token.type == TokenType::Minus && numeric(right)) return e.type = right;
        throw CompileError("semântica", e.token, "operador unário '" + e.text + "' incompatível com " + typeName(right));
    }
    case ExprKind::Binary: {
        const Type left = expression(*e.left);
        const Type right = expression(*e.right);
        const auto op = e.token.type;
        if (op == TokenType::Plus && (left == Type::String || right == Type::String))
            return e.type = Type::String;
        if (op == TokenType::Plus || op == TokenType::Minus || op == TokenType::Star || op == TokenType::Slash) {
            if (!numeric(left) || !numeric(right))
                throw CompileError("semântica", e.token, "operador aritmético requer números ou concatenação com string");
            return e.type = (left == Type::Float || right == Type::Float) ? Type::Float : Type::Int;
        }
        if (op == TokenType::Percent) {
            if (left != Type::Int || right != Type::Int)
                throw CompileError("semântica", e.token, "operador '%' requer dois int");
            return e.type = Type::Int;
        }
        if (op == TokenType::Equal || op == TokenType::NotEqual) {
            if (left != right && !(numeric(left) && numeric(right)))
                throw CompileError("semântica", e.token, "tipos incompatíveis na comparação de igualdade");
            return e.type = Type::Bool;
        }
        if (op == TokenType::Less || op == TokenType::LessEqual ||
            op == TokenType::Greater || op == TokenType::GreaterEqual) {
            if (!numeric(left) || !numeric(right))
                throw CompileError("semântica", e.token, "comparação de ordem requer números");
            return e.type = Type::Bool;
        }
        if (op == TokenType::And || op == TokenType::Or) {
            if (left != Type::Bool || right != Type::Bool)
                throw CompileError("semântica", e.token, "operador lógico requer dois bool");
            return e.type = Type::Bool;
        }
        break;
    }
    }
    throw CompileError("semântica", e.token, "expressão inválida");
}

void Semantic::statement(Stmt& s) {
    switch (s.kind) {
    case StmtKind::Block:
        pushScope();
        for (auto& child : s.statements) statement(*child);
        popScope();
        break;
    case StmtKind::VarDecl: {
        s.cName = defineVariable(s.token, s.name, s.declaredType).cName;
        if (s.expression) requireAssignable(s.token, s.declaredType, expression(*s.expression));
        break;
    }
    case StmtKind::Assign: {
        auto var = resolveVariable(s.token, s.name);
        s.cName = var.cName;
        requireAssignable(s.token, var.type, expression(*s.expression));
        break;
    }
    case StmtKind::Input: {
        auto var = resolveVariable(s.token, s.name);
        s.cName = var.cName;
        s.declaredType = var.type;
        break;
    }
    case StmtKind::Print: case StmtKind::Call:
        expression(*s.expression);
        break;
    case StmtKind::Return:
        if (!insideFunction_) throw CompileError("semântica", s.token, "return só pode ocorrer dentro de func");
        requireAssignable(s.token, expectedReturn_, expression(*s.expression));
        break;
    case StmtKind::If:
        if (expression(*s.condition) != Type::Bool)
            throw CompileError("semântica", s.token, "condição de if deve ser bool");
        statement(*s.thenBranch);
        if (s.elseBranch) statement(*s.elseBranch);
        break;
    case StmtKind::While:
        if (expression(*s.condition) != Type::Bool)
            throw CompileError("semântica", s.token, "condição de while deve ser bool");
        statement(*s.thenBranch);
        break;
    case StmtKind::For:
        pushScope(); // variáveis introduzidas no cabeçalho vivem até o fim do for
        if (s.initializer) statement(*s.initializer);
        if (s.condition && expression(*s.condition) != Type::Bool)
            throw CompileError("semântica", s.token, "condição de for deve ser bool");
        if (s.update) statement(*s.update);
        statement(*s.thenBranch);
        popScope();
        break;
    }
}
bool Semantic::definitelyReturns(const Stmt& s) const {
    if (s.kind == StmtKind::Return) return true;
    if (s.kind == StmtKind::If)
        return s.elseBranch && definitelyReturns(*s.thenBranch) && definitelyReturns(*s.elseBranch);
    if (s.kind == StmtKind::Block) {
        for (const auto& child : s.statements) if (definitelyReturns(*child)) return true;
    }
    return false;
}
} // namespace macs
