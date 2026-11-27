# MACSLang Compiler 2.0 — projeto didático multiplataforma (C++17)

**Disciplina:** Compiladores — Ciência da Computação  
**Linguagem de origem:** MACSLang, imperativa, estruturada, estaticamente tipada  
**Linguagem intermediária:** C11  
**Sistemas contemplados:** macOS Apple Silicon (ARM64), Windows x86 (32 bits), Windows x64 (64 bits); Linux nativo para desenvolvimento e testes  
**Implementação:** C++17, CMake, C11 e compilador C nativo (Apple Clang, MSVC ou MinGW-w64)

> **Escolha arquitetural:** existe **um único compilador** e **uma única gramática MACSLang**. O front-end e o gerador de C11 são compartilhados. Apenas o driver que invoca o compilador nativo, a escolha do alvo e pequenos aspectos do runtime dependem do sistema operacional. Isto é diferente de ter dois projetos que podem evoluir de maneira divergente.

## 1. Arquitetura

```mermaid
flowchart TD
  A["Arquivo .macs"] --> B["Lexer — tokens"]
  B --> C["Parser — AST"]
  C --> D["Semantic — símbolos e tipos"]
  D --> E["CodeGenerator — código C11"]
  E --> F{"Target + Toolchain"}
  F -->|macos-arm64 / Apple Clang| M["Mach-O ARM64 — Mac M3"]
  F -->|windows-x86 / MSVC ou MinGW-w64| W["PE/COFF x86 — Windows 32 bits"]
  F -->|windows-x64 / MSVC ou MinGW-w64| X["PE/COFF x64 — Windows 64 bits"]
  F -->|linux-native / GCC ou Clang| L["ELF — Linux nativo"]
```

O compilador MACSLang **não emite instruções de máquina diretamente**. Seu backend produz C11, que é compilado e vinculado com `runtime/macs_runtime.c` por ferramentas nativas. O `BinaryFormat.cpp` confere o cabeçalho resultante, evitando declarar erroneamente um executável ELF como Windows/x86.

### Hospedeiro e destino não são sinônimos

- **Hospedeiro (host):** onde `macsc` é executado; por exemplo, macOS/ARM64 ou Windows/x64.
- **Destino (target):** arquitetura e formato do executável produzido; por exemplo, Windows/x86 implica um arquivo **PE de 32 bits**, não apenas "Windows".
- **Toolchain:** compilador C e linker empregados no backend; por exemplo, `cl.exe` (MSVC), `gcc.exe` (MinGW-w64) ou Apple Clang.
- **CMake:** compila o próprio `macsc`; `--target` configura **a saída dos programas MACSLang**, não a arquitetura do compilador C++.

## 2. Requisitos e instalação macOS (MacBook M3)

Instale as ferramentas de linha de comando do Xcode, CMake e opcionalmente Python 3:

```bash
xcode-select --install
# Se necessário: brew install cmake python
cmake -S . -B build/macos -DCMAKE_BUILD_TYPE=Debug \
  -DMACSLANG_DEFAULT_TARGET=macos-arm64
cmake --build build/macos -j 4
ctest --test-dir build/macos --output-on-failure
```

Compile um exemplo e execute:

```bash
./build/macos/macsc examples/01_fatorial.macs -o fatorial --target macos-arm64
./fatorial
file fatorial                  # Mach-O 64-bit executable arm64
```

**Opção rápida:** `./scripts/build_macos.sh`.

## 3. Requisitos e instalação Windows/x86 (32 bits)

### Opção A — Visual Studio 2022 + MSVC (recomendada para a turma)

Instale **Visual Studio 2022 Community** (ou Build Tools) com a carga de trabalho **Desktop development with C++**, ferramentas CMake e **MSVC x86 build tools** e **Windows SDK com suporte a C11**. Tenha Python 3 disponível para executar os testes.

Abra **x86 Native Tools Command Prompt for VS 2022** (ou Developer PowerShell configurado para `-arch=x86`):

```bat
cmake -S . -B build\windows-x86 -G "Visual Studio 17 2022" -A Win32 -DMACSLANG_DEFAULT_TARGET=windows-x86 -DMACSLANG_DEFAULT_TOOLCHAIN=msvc
cmake --build build\windows-x86 --config Debug
ctest --test-dir build\windows-x86 -C Debug --output-on-failure
build\windows-x86\Debug\macsc.exe --print-config
build\windows-x86\Debug\macsc.exe examples\01_fatorial.macs -o fatorial --target windows-x86 --toolchain msvc
fatorial.exe
```

O comando CMake `-A Win32` configura o compilador **MACSLang** para executar como x86. O `--target windows-x86` configura o **executável gerado** como x86; o driver passa `/MACHINE:X86` ao linker. É indispensável que `cl.exe` e as bibliotecas **x86** estejam disponíveis no terminal; `/MACHINE:X86` sozinho **não transforma objetos x64 em x86**.

Para inspecionar o executável no Developer Command Prompt:

```bat
dumpbin /headers fatorial.exe | findstr /i machine
```

O resultado precisa indicar máquina `14C` (x86). O `macsc` também verifica esse cabeçalho automaticamente após a linkedição.

**Opção rápida:** `scripts\build_windows_x86.bat` (deve ser executado no terminal de desenvolvimento x86).

### Opção B — MinGW-w64 x86 + CMake (alternativa)

Instale GCC/MinGW-w64 com **bibliotecas de destino i686/x86**, CMake e Python 3. O GCC adequado deve conseguir compilar e vincular um programa C de 32 bits. Em um terminal onde esse compilador esteja no `PATH`:

```bat
cmake -S . -B build\mingw-x86 -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DMACSLANG_DEFAULT_TARGET=windows-x86 -DMACSLANG_DEFAULT_TOOLCHAIN=gnu
cmake --build build\mingw-x86
ctest --test-dir build\mingw-x86 --output-on-failure
build\mingw-x86\macsc.exe examples\01_fatorial.macs -o fatorial --target windows-x86 --toolchain gnu --cc gcc.exe
fatorial.exe
```

O driver acrescenta `-m32`. Um GCC x64 sem runtime/libraries 32-bit não é suficiente. Não misture geradores CMake e toolchains no mesmo diretório `build`.


## 4. Configuração por projeto ou por comando

O projeto suporta duas formas complementares:

**Valores-padrão, na configuração CMake:**

```bash
cmake -S . -B build -DMACSLANG_DEFAULT_TARGET=auto \
  -DMACSLANG_DEFAULT_TOOLCHAIN=auto \
  -DMACSLANG_DEFAULT_CC=""
```

**Sobrescrita na CLI, por compilação de um arquivo `.macs`:**

```bash
macsc exemplo.macs --target macos-arm64 --toolchain gnu --cc clang
macsc exemplo.macs --target windows-x86 --toolchain msvc --cc cl.exe
macsc exemplo.macs --target windows-x86 --toolchain gnu --cc i686-w64-mingw32-gcc
```

Os exemplos acima mostram **seleção de ferramentas**, não garantem que todos os SDKs estejam presentes na máquina. No Windows, o exemplo MinGW utiliza um compilador `gcc.exe` x86 instalado; o nome `i686-w64-mingw32-gcc` é típico de compilação cruzada (host Linux/macOS) e depende da instalação de bibliotecas MinGW-w64.

| Parâmetro | Valores | Efeito |
|---|---|---|
| `--target` | `auto`, `macos-arm64`, `windows-x86`, `windows-x64`, `linux-native` | formato/arquitetura do executável |
| `--toolchain` | `auto`, `gnu`, `msvc` | sintaxe de compilação GCC/Clang ou MSVC |
| `--cc` | caminho/nome de compilador C | seleciona o processo externo |
| `-o` | caminho do arquivo | nome da saída (Windows recebe `.exe`) |
| `--tokens` | — | exibe análise léxica sem linkedição |
| `--ast` | — | exibe AST anotada e tipada |
| `--check` | — | realiza validação semântica |
| `--emit-c arquivo.c` | — | grava código C11, sem gerar executável salvo se também usar `-o` |
| `--keep-c` | — | preserva C11 da compilação normal |
| `--print-config` | — | mostra destino, ferramenta e compilador C efetivos |

**Com `auto`:** no macOS o destino é `macos-arm64`; no Windows ele segue a arquitetura do `macsc` (x86 ou x64); no Linux é `linux-native`. O `msvc` é escolhido automaticamente quando `macsc` foi construído com MSVC; em outros casos usa a interface GNU. Os comandos de target **não baixam** nem instalam compiladores ou SDKs ausentes.

## 5. Estrutura do repositório

```text
MACSLang_Multiplataforma/
├── CMakeLists.txt
├── README.md
├── include/macslang/
│   ├── Token.hpp, Diagnostic.hpp, Lexer.hpp
│   ├── AST.hpp, Parser.hpp, Semantic.hpp
│   ├── CodeGenerator.hpp, ASTPrinter.hpp
│   ├── BackendDriver.hpp      seleção de alvo, compilador e flags
│   ├── Process.hpp            processo externo sem shell
│   └── BinaryFormat.hpp       validação PE/Mach-O/ELF
├── src/
│   ├── Lexer.cpp, Parser.cpp, Semantic.cpp, CodeGenerator.cpp
│   ├── ASTPrinter.cpp, main.cpp
│   ├── BackendDriver.cpp
│   ├── Process.cpp
│   └── BinaryFormat.cpp
├── runtime/macs_runtime.h, macs_runtime.c
├── examples/                cinco programas .macs
├── tests/                   suíte Python e oito códigos inválidos
├── scripts/build_macos.sh
├── scripts/build_windows_x86.bat
└── .github/workflows/       matrizes de compilação/regressão
```

## 6. Cinco programas MACSLang

| Exemplo | Tema | Entrada esperada |
|---|---|---|
| `01_fatorial.macs` | função, `for`, multiplicação, entrada/saída | `5` |
| `02_fibonacci_recursivo.macs` | recursão, condicionais | nenhuma |
| `03_numero_primo.macs` | laço `while`, módulo, `bool` | nenhuma |
| `04_temperaturas.macs` | `float`, promoção numérica, funções | `25` |
| `05_tipos_strings_e_blocos.macs` | strings, char, bool, blocos e escopo | nenhuma |

A **mesma fonte** `.macs` deve compilar nas duas plataformas, sem diretivas condicionais ou alterações de sintaxe.


## 7. Testes e aceite

```bash
ctest --test-dir build/macos --output-on-failure
# ou, se usar a pasta build convencional:
ctest --test-dir build --output-on-failure
```

No Visual Studio com gerador multiconfiguração, acrescente `-C Debug`. A suíte automática (Python padrão) compila e executa **cinco exemplos**, testa **oito erros intencionais**, verifica **duas integrações adicionais**, exibe **tokens/AST/C11** e checa a arquitetura dos artefatos. Também usa diretórios temporários contendo espaços para verificar a passagem segura dos argumentos ao compilador externo. Em hosts POSIX há ainda um teste adicional com **compilador simulado** que inspeciona `-m32` e confere a rejeição de cabeçalhos incompatíveis; esse teste não substitui uma validação real em Windows.

**Validação executada nesta entrega:** build C++ e testes ponta a ponta aprovados em **Linux**. O projeto contém os caminhos de Windows/PE e macOS/Mach-O, mas a execução real dessas versões deve ser confirmada em host Windows e Apple Silicon. O workflow `.github/workflows/ci.yml` foi incluído como mecanismo de validação em CI, não como comprovação de que essa execução já ocorreu.


