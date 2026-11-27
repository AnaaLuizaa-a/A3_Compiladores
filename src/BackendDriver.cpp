#include "macslang/BackendDriver.hpp"
#include "macslang/Process.hpp"
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef MACSLANG_RUNTIME_DIR
#error "Configure o diretório do runtime pelo CMake"
#endif
namespace fs = std::filesystem;
namespace macs {
Target parseTarget(const std::string& name) {
    if (name == "auto") return Target::Auto;
    if (name == "macos-arm64") return Target::MacOSArm64;
    if (name == "windows-x86") return Target::WindowsX86;
    if (name == "windows-x64") return Target::WindowsX64;
    if (name == "linux-native") return Target::LinuxNative;
    throw std::runtime_error("alvo desconhecido '" + name + "'. Use auto, macos-arm64, windows-x86, windows-x64 ou linux-native");
}
Toolchain parseToolchain(const std::string& name) {
    if (name == "auto") return Toolchain::Auto;
    if (name == "gnu") return Toolchain::GNU;
    if (name == "msvc") return Toolchain::MSVC;
    throw std::runtime_error("toolchain desconhecida '" + name + "'. Use auto, gnu ou msvc");
}
Target resolveTarget(Target target) {
    if (target != Target::Auto) return target;
#ifdef _WIN32
    return sizeof(void*) == 4 ? Target::WindowsX86 : Target::WindowsX64;
#elif defined(__APPLE__)
    return Target::MacOSArm64;
#else
    return Target::LinuxNative;
#endif
}
Toolchain resolveToolchain(Toolchain toolchain) {
    if (toolchain != Toolchain::Auto) return toolchain;
#ifdef _MSC_VER
    return Toolchain::MSVC;
#else
    return Toolchain::GNU;
#endif
}
const char* targetName(Target t) {
    switch (t) {
    case Target::Auto: return "auto";
    case Target::MacOSArm64: return "macos-arm64";
    case Target::WindowsX86: return "windows-x86";
    case Target::WindowsX64: return "windows-x64";
    case Target::LinuxNative: return "linux-native";
    }
    return "?";
}
const char* toolchainName(Toolchain t) {
    switch (t) {
    case Toolchain::Auto: return "auto";
    case Toolchain::GNU: return "gnu";
    case Toolchain::MSVC: return "msvc";
    }
    return "?";
}
std::string defaultCCompiler(Toolchain toolchain) {
    if (toolchain == Toolchain::MSVC) return "cl.exe";
#ifdef __APPLE__
    return "clang";
#elif defined(_WIN32)
    return "gcc.exe"; // MinGW-w64; use --cc se precisar selecionar outro driver
#else
    return "cc";
#endif
}

namespace {
// No Windows a compilação MSVC cria arquivos .obj; mantenha-os em diretório isolado.
struct TemporaryObjectDirectory {
    fs::path path;
    explicit TemporaryObjectDirectory(bool active) {
        if (!active) return;
        const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int attempt = 0; attempt < 100; ++attempt) {
            const fs::path candidate = fs::temp_directory_path() /
                ("macslang-objetos-" + std::to_string(now) + "-" + std::to_string(attempt));
            std::error_code error;
            if (fs::create_directory(candidate, error)) { path = candidate; return; }
        }
        throw std::runtime_error("não foi possível criar diretório temporário para objetos MSVC");
    }
    ~TemporaryObjectDirectory() {
        if (path.empty()) return;
        std::error_code error;
        fs::remove_all(path, error);
    }
};
}
int compileNative(Target requestedTarget, Toolchain requestedToolchain,
                  const std::string& compiler, const fs::path& generated,
                  const fs::path& output) {
    const Target target = resolveTarget(requestedTarget);
    const Toolchain toolchain = resolveToolchain(requestedToolchain);
    if (toolchain == Toolchain::MSVC && target != Target::WindowsX86 && target != Target::WindowsX64)
        throw std::runtime_error("MSVC só gera executáveis Windows; use --toolchain gnu para este alvo");
    if (target == Target::MacOSArm64) {
#ifndef __APPLE__
        throw std::runtime_error("macos-arm64 requer Apple Clang e SDK macOS no hospedeiro macOS");
#endif
    }
    if (target == Target::LinuxNative) {
#if defined(_WIN32) || defined(__APPLE__)
        throw std::runtime_error("linux-native requer Linux; cross-compilation Linux não está configurada");
#endif
    }
    if (toolchain == Toolchain::MSVC) {
#ifndef _WIN32
        throw std::runtime_error("MSVC requer ambiente Windows com Developer Command Prompt");
#endif
    }
    const fs::path runtimeDir = fs::u8path(MACSLANG_RUNTIME_DIR);
    const fs::path runtime = runtimeDir / "macs_runtime.c";
    // Caminhos absolutos: compiladores C não precisam assumir diretório de execução.
    const fs::path source = fs::absolute(generated);
    const fs::path exe = fs::absolute(output);
    TemporaryObjectDirectory objDir(toolchain == Toolchain::MSVC);
    std::vector<std::string> args;
    args.push_back(compiler.empty() ? defaultCCompiler(toolchain) : compiler);
    if (toolchain == Toolchain::MSVC) {
        args.insert(args.end(), {"/nologo", "/std:c11", "/utf-8", "/W4", "/Od"});
        args.push_back("/I" + runtimeDir.u8string());
        // /Fo com terminador de diretório instrui o cl a criar um .obj por C.
        std::string folder = objDir.path.u8string();
        folder.push_back(fs::path::preferred_separator);
        args.push_back("/Fo" + folder);
        args.push_back(source.u8string());
        args.push_back(runtime.u8string());
        args.push_back("/Fe:" + exe.u8string());
        args.push_back("/link");
        args.push_back(target == Target::WindowsX86 ? "/MACHINE:X86" : "/MACHINE:X64");
    } else {
        args.insert(args.end(), {"-std=c11", "-O0", "-g", "-Wall", "-Wextra"});
        if (target == Target::MacOSArm64) {
            args.insert(args.end(), {"-arch", "arm64"});
        } else if (target == Target::WindowsX86) {
            args.push_back("-m32");
        } else if (target == Target::WindowsX64) {
            args.push_back("-m64");
        }
        args.push_back("-I");
        args.push_back(runtimeDir.u8string());
        args.push_back(source.u8string());
        args.push_back(runtime.u8string());
        args.push_back("-o");
        args.push_back(exe.u8string());
    }
    return runProcess(args);
}
}
