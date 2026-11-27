# Cinco exemplos executáveis — MACSLang

Todos os arquivos usam a extensão `.macs`, e podem ser compilados na raiz do projeto com o executável construído pelo CMake.

| Programa | Conceito | Comando | Entrada | Resultado principal |
|---|---|---|---|---|
| `01_fatorial.macs` | função, `for`, `input`, string + int | `./build/macsc examples/01_fatorial.macs -o fatorial` | `5` | `O fatorial de 5 é 120` |
| `02_fibonacci_recursivo.macs` | recursão e `if/else` | `./build/macsc examples/02_fibonacci_recursivo.macs -o fibonacci` | — | `Fibonacci(10) = 55` |
| `03_numero_primo.macs` | `while`, `%`, booleanos | `./build/macsc examples/03_numero_primo.macs -o primo` | — | `29 é primo` |
| `04_temperaturas.macs` | `float` e conversão numérica | `./build/macsc examples/04_temperaturas.macs -o temperaturas` | `25` | `Fahrenheit = 77`, `Kelvin = 298.15` |
| `05_tipos_strings_e_blocos.macs` | `char`, `bool`, `string`, escopos | `./build/macsc examples/05_tipos_strings_e_blocos.macs -o tipos` | — | saudação e três iterações |

Depois da compilação, execute `./fatorial`, `./fibonacci`, `./primo`, `./temperaturas` ou `./tipos`. Nomes com `-o` são sugestões de saída; não modificam o programa-fonte.

**Para estudar sem executar:** utilize `--tokens`, `--ast`, `--check` e `--emit-c` com qualquer um desses arquivos.

No macOS ARM64, compile por exemplo com `./build/macos/macsc examples/01_fatorial.macs -o fatorial` e execute `./fatorial`. No Windows/x86 com Visual Studio 2022, use `build\windows-x86\Debug\macsc.exe examples\01_fatorial.macs --target windows-x86 --toolchain msvc -o fatorial` e execute `fatorial.exe`. A gramática e os programas `.macs` são idênticos entre as plataformas. Veja os guias `../README.md`, `../docs/09_PORTABILIDADE_E_TARGETS.md` e `../docs/10_GUIA_WINDOWS_X86.md`.

Atenção: o exemplo de fatorial acompanha a definição original e pressupõe **número inteiro não negativo**; com `int` de 64 bits, `20!` cabe no intervalo e `21!` ultrapassa sua capacidade. A linguagem versão 1.0 não implementa checagem automática de overflow de inteiros.
