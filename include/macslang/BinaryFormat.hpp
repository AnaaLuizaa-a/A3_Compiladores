#pragma once
#include "macslang/BackendDriver.hpp"
#include <filesystem>
namespace macs {
// Uma verificação do cabeçalho previne a rotulagem enganosa do artefato:
// - PE/COFF x86 (0x014c) ou x64 (0x8664)
// - Mach-O 64-bit ARM64 (CPU_TYPE_ARM64)
// - ELF nativo Linux
void verifyBinaryFormat(const std::filesystem::path& executable, Target target);
}
