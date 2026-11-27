#!/usr/bin/env python3
"""Teste de contrato do driver, NÃO substitui um GCC/MinGW nem valida Windows real.
Cria um compilador C *simulado* que escreve um cabeçalho PE x86 mínimo,
confere -m32/.exe e rejeita um artefato com cabeçalho errado.
Somente POSIX: no Windows, a prova de backend real é test_examples.py com MSVC.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

assert os.name != "nt", "Este teste de duplo de compilador só é executado em POSIX"
macsc = Path(sys.argv[1]).resolve()
project = Path(sys.argv[2]).resolve()

fake_compiler = r'''#!/usr/bin/env python3
import os, sys, struct
from pathlib import Path
argv = sys.argv[1:]
if "-m32" not in argv: sys.exit(5)
try: dst = Path(argv[argv.index("-o") + 1])
except (ValueError, IndexError): sys.exit(6)
if dst.suffix != ".exe": sys.exit(7)
# Header minimal, intencionalmente sem payload executável (teste de contrato).
if os.environ.get("MACS_TEST_BAD_PE"):
    dst.write_bytes(b"\x7fELF" + bytes(100))
else:
    out = bytearray(128)
    out[0:2] = b"MZ"
    struct.pack_into("<I", out, 0x3c, 0x40)
    out[0x40:0x44] = b"PE\0\0"
    struct.pack_into("<H", out, 0x44, 0x014c)
    dst.write_bytes(out)
'''
# Não utilizar script simulado como prova da execução no Windows: só valida
# montagem dos parâmetros e detecção de formato.
with tempfile.TemporaryDirectory(prefix="macslang PE mock ") as d:
    mock = Path(d) / "cc mock"
    mock.write_text(fake_compiler, encoding="utf-8")
    mock.chmod(0o755)
    output = Path(d) / "fatorial mock"
    cmd = [str(macsc), str(project / "examples/01_fatorial.macs"),
           "--target", "windows-x86", "--toolchain", "gnu",
           "--cc", str(mock), "-o", str(output)]
    ok = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8")
    assert ok.returncode == 0, ok.stderr
    assert output.with_suffix(".exe").exists(), "nome PE .exe ausente"
    bad = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8",
                         env={**os.environ, "MACS_TEST_BAD_PE": "1"})
    assert bad.returncode != 0 and "não corresponde ao alvo esperado" in bad.stderr, bad.stderr
print("PASS contrato PE x86 (compilador simulado) e rejeição de formato errado")
