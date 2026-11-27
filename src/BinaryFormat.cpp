#include "macslang/BinaryFormat.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace macs {
namespace {
using Header = std::array<unsigned char, 64>;
uint16_t little16(const unsigned char* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}
uint32_t little32(const unsigned char* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
void fail(const std::filesystem::path& path, const char* expected) {
    throw std::runtime_error("artefato '" + path.u8string() +
                             "' não corresponde ao alvo esperado: " + expected);
}
}
void verifyBinaryFormat(const std::filesystem::path& executable, Target requested) {
    const Target target = resolveTarget(requested);
    std::ifstream f(executable, std::ios::binary);
    if (!f) throw std::runtime_error("o backend não produziu o executável esperado: " + executable.u8string());
    Header h{};
    f.read(reinterpret_cast<char*>(h.data()), static_cast<std::streamsize>(h.size()));
    if (f.gcount() != static_cast<std::streamsize>(h.size()))
        throw std::runtime_error("executável incompleto: " + executable.u8string());
    if (target == Target::LinuxNative) {
        if (h[0] != 0x7f || h[1] != 'E' || h[2] != 'L' || h[3] != 'F')
            fail(executable, "ELF/Linux");
        return;
    }
    if (target == Target::MacOSArm64) {
        // Magic Mach-O 64-bit little endian; CPU_TYPE_ARM64 = 0x0100000c.
        if (little32(h.data()) != 0xfeedfacf || little32(h.data() + 4) != 0x0100000c)
            fail(executable, "Mach-O/ARM64");
        return;
    }
    if (target == Target::WindowsX86 || target == Target::WindowsX64) {
        if (h[0] != 'M' || h[1] != 'Z') fail(executable, "PE/COFF Windows");
        const uint32_t offset = little32(h.data() + 0x3c);
        // Assinatura PE de 4 bytes + Machine de 2 bytes.
        f.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        unsigned char signatureAndMachine[6]{};
        f.read(reinterpret_cast<char*>(signatureAndMachine), sizeof(signatureAndMachine));
        if (f.gcount() != 6 || signatureAndMachine[0] != 'P' ||
            signatureAndMachine[1] != 'E' || signatureAndMachine[2] != 0 || signatureAndMachine[3] != 0)
            fail(executable, "PE/COFF Windows");
        const uint16_t machine = little16(signatureAndMachine + 4);
        if (machine != (target == Target::WindowsX86 ? 0x014c : 0x8664))
            fail(executable, target == Target::WindowsX86 ? "PE x86 de 32 bits" : "PE x64 de 64 bits");
    }
}
}
