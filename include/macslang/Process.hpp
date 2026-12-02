#pragma once
#include <string>
#include <vector>

namespace macs {
// Executa um programa externo SEM passar por um shell.
// Windows: CreateProcessW (linha de comando adequadamente escapada).
// POSIX: fork + execvp + waitpid.
int runProcess(const std::vector<std::string>& arguments);
}
