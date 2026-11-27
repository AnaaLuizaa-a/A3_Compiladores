#pragma once
#include <filesystem>
#include <string>
namespace macs {
enum class Target { Auto, MacOSArm64, WindowsX86, WindowsX64, LinuxNative };
enum class Toolchain { Auto, GNU, MSVC };
Target parseTarget(const std::string& name);
Toolchain parseToolchain(const std::string& name);
Target resolveTarget(Target target);
Toolchain resolveToolchain(Toolchain toolchain);
const char* targetName(Target target);
const char* toolchainName(Toolchain toolchain);
std::string defaultCCompiler(Toolchain toolchain);
// O driver transforma uma unidade de tradução C11 + runtime em executável.
// Um alvo Windows é sempre PE (.exe); no macOS/ARM64 é Mach-O; no Linux é ELF.
int compileNative(Target target, Toolchain toolchain,
                  const std::string& compiler,
                  const std::filesystem::path& generated,
                  const std::filesystem::path& output);
}
