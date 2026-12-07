"""Compila a biblioteca dinâmica do quadro (build/kanban.dll ou build/libkanban.so)
e o autoteste em C (build/kanban_test), depois roda o autoteste.

Uso: python build.py

Compilador: variável CC, ou gcc/clang/cc no PATH, ou o clang embutido no
pacote pip "ziglang" (útil no Windows sem MinGW/Windows SDK).
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "build"
SOURCES = ["src/stack.c", "src/kanban.c"]
WINDOWS = sys.platform == "win32"
LIB = BUILD / ("kanban.dll" if WINDOWS else "libkanban.so")
TEST = BUILD / ("kanban_test.exe" if WINDOWS else "kanban_test")


def find_compiler():
    """Devolve o comando do compilador C como lista, ou encerra com instrução de instalação."""
    for name in (os.environ.get("CC"), "gcc", "clang", "cc"):
        if name and shutil.which(name):
            return [name]
    try:
        import ziglang  # noqa: F401
    except ImportError:
        sys.exit("Nenhum compilador C encontrado. Instale gcc/clang ou rode: pip install ziglang")
    return [sys.executable, "-m", "ziglang", "cc"]


def run(cmd):
    """Mostra e executa um comando, abortando se ele falhar."""
    print(" ".join(map(str, cmd)))
    subprocess.run(cmd, cwd=ROOT, check=True)


def main():
    """Compila a biblioteca e o autoteste e executa o autoteste."""
    cc = find_compiler()
    flags = ["-Wall", "-Wextra", "-O2", "-Iinclude"]
    BUILD.mkdir(exist_ok=True)
    run(cc + flags + ["-shared"] + ([] if WINDOWS else ["-fPIC"]) + SOURCES + ["-o", LIB])
    run(cc + flags + SOURCES + ["src/main.c", "-o", TEST])
    run([TEST])


if __name__ == "__main__":
    main()
