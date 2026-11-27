#!/usr/bin/env python3
"""Testes ponta a ponta sem dependências externas (Python da biblioteca padrão).

Uso: python3 tests/test_examples.py ./build/macsc .
Etapas testadas: tokens -> AST -> semântica -> C11 -> Clang -> execução.
"""
from pathlib import Path
import os
import struct
import subprocess
import sys
import tempfile

compiler = Path(sys.argv[1]).resolve()
def exe_path(path):
    return path.with_suffix(".exe") if os.name == "nt" else path

def assert_native_image(path):
    raw = path.read_bytes()
    if os.name == "nt":
        assert raw.startswith(b"MZ"), "Artefato Windows não é PE"
        pe_offset = struct.unpack_from("<I", raw, 0x3c)[0]
        assert raw[pe_offset:pe_offset+4] == b"PE\0\0"
        machine = struct.unpack_from("<H", raw, pe_offset+4)[0]
        expected = 0x014c if struct.calcsize("P") == 4 else 0x8664
        assert machine == expected, f"PE não corresponde ao host Windows (0x{machine:x})"
    elif sys.platform == "darwin":
        assert raw[:4] == b"\xcf\xfa\xed\xfe", "Imagem não é Mach-O 64-bit"
        assert struct.unpack_from("<I", raw, 4)[0] == 0x0100000c, "Imagem não é ARM64"
    else:
        assert raw.startswith(b"\x7fELF"), "Imagem não é ELF"

root = Path(sys.argv[2]).resolve()

cases = [
    ("01_fatorial.macs", "5\n", "Digite um número para calcular o fatorial:\nO fatorial de 5 é 120\n"),
    ("02_fibonacci_recursivo.macs", "", "Fibonacci(10) = 55\n"),
    ("03_numero_primo.macs", "", "29 é primo\n"),
    ("04_temperaturas.macs", "25\n", "Temperatura em Celsius:\nFahrenheit = 77\nKelvin = 298.15\n"),
    ("05_tipos_strings_e_blocos.macs", "", "Olá, Ada (A)\nEscopo interno: Grace\nEscopo externo: Ada\nIteração 1\nIteração 2\nIteração 3\nFlag ativa: true\n"),
]

def run(args, **kwargs):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, encoding="utf-8", **kwargs)

with tempfile.TemporaryDirectory(prefix="macslang testes com espacos ") as temp:
    conf = run([compiler, "--print-config"])
    assert conf.returncode == 0 and "Alvo:" in conf.stdout and "Toolchain:" in conf.stdout
    bad_target = run([compiler, "--target", "alvo-inexistente", root / "examples" / "01_fatorial.macs", "--check"])
    assert bad_target.returncode != 0 and "alvo desconhecido" in bad_target.stderr
    print("PASS configuração: defaults, alvo inválido e diretórios com espaços")
    for fname, stdin, expected in cases:
        src = root / "examples" / fname
        exe = exe_path(Path(temp) / Path(fname).stem)
        compiled = run([compiler, src, "-o", exe])
        assert compiled.returncode == 0, f"Falha ao compilar {fname}:\n{compiled.stderr}"
        assert_native_image(exe)
        result = run([exe], input=stdin)
        assert result.returncode == 0, f"Erro de execução em {fname}:\n{result.stderr}"
        assert result.stdout == expected, (
            f"Saída inesperada em {fname}:\nesperado={expected!r}\nrecebido={result.stdout!r}"
        )
        validated = run([compiler, src, "--check"])
        assert validated.returncode == 0, f"--check falhou em {fname}: {validated.stderr}"
        print(f"PASS positivo: {fname}")
        if fname == "01_fatorial.macs":
            tokens = run([compiler, src, "--tokens"])
            assert tokens.returncode == 0 and "LITERAL_INT" in tokens.stdout
            ast = run([compiler, src, "--ast"])
            assert ast.returncode == 0 and "Binário * : int" in ast.stdout
            generated = Path(temp) / "fatorial.c"
            emitted = run([compiler, src, "--emit-c", generated])
            assert emitted.returncode == 0 and generated.exists(), emitted.stderr
            assert "macs_concat(" in generated.read_text(encoding="utf-8")
            assert "macs_fn_1" in generated.read_text(encoding="utf-8")
            print("PASS observabilidade: --tokens, --ast e --emit-c")

    # Regressão dos diagnósticos: o compilador precisa rejeitar todos os programas inválidos.
    invalid = list(sorted((root / "tests" / "invalid").glob("*.macs")))
    assert len(invalid) == 8
    for src in invalid:
        validated = run([compiler, src, "--check"])
        assert validated.returncode != 0, f"Programa inválido foi aceito: {src.name}"
        assert "linha" in validated.stderr, f"Diagnóstico sem posição em {src.name}"
        print(f"PASS negativo: {src.name}")

    # Um exemplo com forward declaration, for sem cabeçalho completo, promoção numérica e escapes.
    extra = Path(temp) / "integracao.macs"
    extra.write_text('''
print("Soma: " + dobro(3));
func dobro(x: float): float { return x * 2; }
var x: int = 1;
for (; x < 3; x = x + 1) { print("ok"); }
print("Escape\\ncorreto");
''', encoding="utf-8")
    exe = exe_path(Path(temp) / "integracao")
    compiled = run([compiler, extra, "-o", exe])
    assert compiled.returncode == 0, compiled.stderr
    result = run([exe])
    assert result.stdout == "Soma: 6\nok\nok\nEscape\ncorreto\n", result.stdout
    print("PASS integração: forward reference, conversão, laço e escapes")

    # Suporte de E/S de todos os tipos e segurança de nomes C.
    io_src = Path(temp) / "entradas.macs"
    io_src.write_text('''
var printf: string;
var main: char;
var flag: bool;
input(printf);
input(main);
input(flag);
print("Pessoa: " + printf);
print("Inicial: " + main);
print("Validação: " + flag);
''', encoding="utf-8")
    io_exe = exe_path(Path(temp) / "entradas")
    compiled = run([compiler, io_src, "-o", io_exe])
    assert compiled.returncode == 0, compiled.stderr
    result = run([io_exe], input="Ana Maria\nA\ntrue\n")
    assert result.returncode == 0, result.stderr
    assert result.stdout == "Pessoa: Ana Maria\nInicial: A\nValidação: true\n", result.stdout
    failed = run([io_exe], input="Ana Maria\nA\nabc\n")
    assert failed.returncode != 0 and "entrada inválida" in failed.stderr
    print("PASS integração E/S: string com espaço, char, bool e entrada inválida")

print("SUCESSO: 5 exemplos, 8 diagnósticos, 2 integrações, inspeção do formato binário e fases.")
