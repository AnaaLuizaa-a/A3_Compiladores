#include "macslang/Process.hpp"
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <filesystem>

namespace {
// O driver e o CMake armazenam os nomes de arquivos em UTF-8.
std::wstring fromUtf8(const std::string& str) {
    if (str.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                           str.c_str(), -1, nullptr, 0);
    if (!length) throw std::runtime_error("conversão UTF-8 para UTF-16 falhou");
    std::wstring result(static_cast<size_t>(length), L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str.c_str(), -1,
                              result.data(), length))
        throw std::runtime_error("conversão UTF-8 para UTF-16 falhou");
    result.pop_back(); // remove o terminador que o Win32 também escreve
    return result;
}
// Regras oficiais para argv do CRT do Windows: barras invertidas antes de aspas.
std::wstring quote(const std::wstring& argument) {
    if (argument.empty()) return L"\"\"";
    if (argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) return argument;
    std::wstring result = L"\"";
    size_t slashes = 0;
    for (const wchar_t c : argument) {
        if (c == L'\\') { ++slashes; continue; }
        if (c == L'\"') {
            result.append(slashes * 2 + 1, L'\\');
            result.push_back(L'\"');
        } else {
            result.append(slashes, L'\\');
            result.push_back(c);
        }
        slashes = 0;
    }
    result.append(slashes * 2, L'\\');
    result.push_back(L'\"');
    return result;
}
std::string winError(DWORD code) {
    return "erro do Windows " + std::to_string(code);
}
}
namespace macs {
int runProcess(const std::vector<std::string>& arguments) {
    if (arguments.empty()) throw std::runtime_error("sem programa externo para executar");
    std::wstring command;
    for (const auto& arg : arguments) {
        if (!command.empty()) command.push_back(L' ');
        command += quote(fromUtf8(arg));
    }
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr,
                        FALSE, 0, nullptr, nullptr, &startup, &process)) {
        throw std::runtime_error("não foi possível iniciar '" + arguments[0] + "': " +
                                 winError(GetLastError()));
    }
    CloseHandle(process.hThread);
    const DWORD waited = WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    if (waited != WAIT_OBJECT_0 || !GetExitCodeProcess(process.hProcess, &exitCode)) {
        const auto error = GetLastError();
        CloseHandle(process.hProcess);
        throw std::runtime_error("falha ao aguardar compilador externo: " + winError(error));
    }
    CloseHandle(process.hProcess);
    return static_cast<int>(exitCode);
}
}
#else
#include <cerrno>
#include <cstdio>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace macs {
int runProcess(const std::vector<std::string>& arguments) {
    if (arguments.empty()) throw std::runtime_error("sem programa externo para executar");
    std::vector<char*> native;
    native.reserve(arguments.size() + 1);
    for (const auto& arg : arguments) native.push_back(const_cast<char*>(arg.c_str()));
    native.push_back(nullptr);
    pid_t pid = fork();
    if (pid < 0) throw std::runtime_error("fork() falhou");
    if (pid == 0) {
        execvp(native[0], native.data());
        perror("não foi possível executar o compilador C");
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR) continue;
        throw std::runtime_error("waitpid() falhou");
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 1);
}
}
#endif
