#include "macslang/ASTPrinter.hpp"
#include "macslang/BackendDriver.hpp"
#include "macslang/BinaryFormat.hpp"
#include "macslang/CodeGenerator.hpp"
#include "macslang/Diagnostic.hpp"
#include "macslang/Lexer.hpp"
#include "macslang/Parser.hpp"
#include "macslang/Semantic.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

#ifndef MACSLANG_DEFAULT_TARGET
#define MACSLANG_DEFAULT_TARGET "auto"
#endif
#ifndef MACSLANG_DEFAULT_TOOLCHAIN
#define MACSLANG_DEFAULT_TOOLCHAIN "auto"
#endif
#ifndef MACSLANG_DEFAULT_CC
#define MACSLANG_DEFAULT_CC ""
#endif

namespace fs = std::filesystem;
namespace {
struct Options {
    std::string source, output, emitC, compiler = MACSLANG_DEFAULT_CC;
    macs::Target target = macs::parseTarget(MACSLANG_DEFAULT_TARGET);
    macs::Toolchain toolchain = macs::parseToolchain(MACSLANG_DEFAULT_TOOLCHAIN);
    bool check = false, tokens = false, ast = false, keepC = false, showConfig = false;
};
void usage() {
    std::cout <<
        "MACSLang - compilador C++17: MACSLang -> C11 -> executável nativo\n\n"
        "Uso:\n"
        "  macsc arquivo.macs [-o nome] [--target ALVO] [--toolchain TIPO] [--cc CAMINHO]\n"
        "  macsc arquivo.macs --emit-c arquivo.c [-o nome]\n"
        "  macsc arquivo.macs --tokens | --ast | --check\n"
        "  macsc --print-config\n\n"
        "Alvos: auto | macos-arm64 | windows-x86 | windows-x64 | linux-native\n"
        "Ferramentas: auto | gnu (GCC/Clang estilo GCC) | msvc (cl.exe)\n"
        "Opções: -o ARQ, --emit-c ARQ, --cc EXECUTAVEL, --keep-c, --check,\n"
        "        --tokens, --ast, --print-config, -h, --help.\n"
        "Padrões definidos no CMake: MACSLANG_DEFAULT_TARGET/TOOLCHAIN/CC.\n";
}
Options parseArguments(int argc, char **argv) {
    Options opts;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { usage(); std::exit(0); }
        if (arg == "-o" || arg == "--emit-c" || arg == "--cc" || arg == "--target" || arg == "--toolchain") {
            if (++i >= argc) throw std::runtime_error("argumento ausente após " + arg);
            const std::string value = argv[i];
            if (arg == "-o") opts.output = value;
            else if (arg == "--emit-c") opts.emitC = value;
            else if (arg == "--cc") opts.compiler = value;
            else if (arg == "--target") opts.target = macs::parseTarget(value);
            else opts.toolchain = macs::parseToolchain(value);
        } else if (arg == "--check") opts.check = true;
        else if (arg == "--tokens") opts.tokens = true;
        else if (arg == "--ast") opts.ast = true;
        else if (arg == "--keep-c") opts.keepC = true;
        else if (arg == "--print-config") opts.showConfig = true;
        else if (!arg.empty() && arg[0] == '-') throw std::runtime_error("opção desconhecida: " + arg);
        else if (!opts.source.empty()) throw std::runtime_error("informe apenas um arquivo .macs");
        else opts.source = arg;
    }
    if (opts.source.empty() && !opts.showConfig)
        throw std::runtime_error("informe o arquivo-fonte .macs (use --help)");
    if (!opts.source.empty() && fs::u8path(opts.source).extension() != ".macs")
        throw std::runtime_error("o fonte deve ter extensão .macs");
    return opts;
}
void save(const fs::path& path, const std::string& contents) {
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("não é possível gravar " + path.u8string());
    output << contents;
    if (!output) throw std::runtime_error("falha de escrita em " + path.u8string());
}
void printConfig(const Options& options) {
    const auto target = macs::resolveTarget(options.target);
    const auto toolchain = macs::resolveToolchain(options.toolchain);
    std::cout << "Alvo: " << macs::targetName(target) << '\n'
              << "Toolchain: " << macs::toolchainName(toolchain) << '\n'
              << "Compilador C: " << (options.compiler.empty() ? macs::defaultCCompiler(toolchain) : options.compiler) << '\n';
}
} // namespace

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        #ifdef _WIN32
        // argv da CRT pode estar em ANSI. O Win32 fornece a linha de comando UTF-16.
        int wideArgc = 0;
        LPWSTR* wideArgs = CommandLineToArgvW(GetCommandLineW(), &wideArgc);
        if (!wideArgs) throw std::runtime_error("CommandLineToArgvW falhou");
        std::vector<std::string> ownedArgs;
        try {
            ownedArgs.reserve(static_cast<size_t>(wideArgc));
            for (int i = 0; i < wideArgc; ++i) {
                const int bytes = WideCharToMultiByte(CP_UTF8, 0, wideArgs[i], -1, nullptr, 0, nullptr, nullptr);
                if (!bytes) throw std::runtime_error("não foi possível ler argumentos Unicode");
                std::string value(static_cast<size_t>(bytes), '\0');
                if (!WideCharToMultiByte(CP_UTF8, 0, wideArgs[i], -1, value.data(), bytes, nullptr, nullptr))
                    throw std::runtime_error("não foi possível converter argumento Unicode");
                value.pop_back();
                ownedArgs.push_back(std::move(value));
            }
        } catch (...) { LocalFree(wideArgs); throw; }
        LocalFree(wideArgs);
        std::vector<char*> cliArgs;
        for (auto& argument : ownedArgs) cliArgs.push_back(argument.data());
        const Options options = parseArguments(static_cast<int>(cliArgs.size()), cliArgs.data());
#else
        const Options options = parseArguments(argc, argv);
#endif
        if (options.showConfig) { printConfig(options); return 0; }
        std::ifstream source(fs::u8path(options.source), std::ios::binary);
        if (!source) throw std::runtime_error("não foi possível abrir " + options.source);
        std::ostringstream buffer; buffer << source.rdbuf();
        macs::Lexer lexer(buffer.str());
        auto tokens = lexer.tokenize();
        if (options.tokens) {
            for (const auto& t : tokens)
                std::cout << t.line << ':' << t.column << "  " << macs::tokenTypeName(t.type)
                          << "  " << t.lexeme << '\n';
            return 0;
        }
        macs::Parser parser(std::move(tokens));
        macs::Program program = parser.parse();
        macs::Semantic semantic;
        semantic.analyze(program);
        if (options.ast) { macs::ASTPrinter::print(program, std::cout); return 0; }
        if (options.check) { std::cout << "OK: análises léxica, sintática e semântica concluídas.\n"; return 0; }
        macs::CodeGenerator generator;
        const std::string code = generator.generate(program);
        fs::path output = options.output.empty() ? fs::u8path(options.source).stem() : fs::u8path(options.output);
        const auto target = macs::resolveTarget(options.target);
        if (target == macs::Target::WindowsX86 || target == macs::Target::WindowsX64) {
            if (output.extension() != ".exe") output += ".exe";
        }
        fs::path generated = options.emitC.empty() ? fs::path(output.u8string() + ".generated.c") : fs::u8path(options.emitC);
        save(generated, code);
        if (!options.emitC.empty()) std::cout << "C11 gerado: " << generated.u8string() << '\n';
        // --emit-c sem -o: não compila executável, apenas mostra C11.
        if (!options.emitC.empty() && options.output.empty()) return 0;
        const auto toolchain = macs::resolveToolchain(options.toolchain);
        const int status = macs::compileNative(target, toolchain, options.compiler, generated, output);
        if (options.emitC.empty() && !options.keepC) {
            std::error_code error;
            fs::remove(generated, error);
        }
        if (status != 0)
            throw std::runtime_error("backend C falhou (código " + std::to_string(status) +
                                     ") para alvo " + macs::targetName(target) +
                                     "; confira compilador C, SDK e bibliotecas de 32/64 bits");
        macs::verifyBinaryFormat(output, target);
        std::cout << "Executável compilado: " << output.u8string() << " [" << macs::targetName(target) << "]\n";
        if (options.keepC && options.emitC.empty()) std::cout << "C11 gerado: " << generated.u8string() << '\n';
        return 0;
    } catch (const macs::CompileError& error) {
        std::cerr << "Erro de compilação - " << error.what() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Erro: " << error.what() << '\n';
    }
    return 1;
}
