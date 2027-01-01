"""Locate and inspect the local assembly tools without running guest code."""

from importlib import import_module
import re
import shutil
import subprocess
import sys

SYNC = "uv sync --locked --project runners/asm"


def assembler():
    if tool := shutil.which("llvm-mc"):
        return tool
    if sys.platform == "darwin":
        for prefix in ("/opt/homebrew", "/usr/local"):
            if tool := shutil.which("llvm-mc", path=f"{prefix}/opt/llvm/bin"):
                return tool
    raise FileNotFoundError("Install LLVM and put llvm-mc on PATH. See workshops/asm/README.md.")


def doctor():
    diagnostics = []

    def info(code, message):
        diagnostics.append(dict(severity="info", code=code, message=message))

    def problem(code, message, hint):
        diagnostics.append(dict(severity="error", code=code, message=message, hint=hint))

    python = f"Python {sys.version.split()[0]}"
    if sys.version_info < (3, 10):
        problem("asm.python", f"{python} is too old.", f"Use Python 3.10+ and run {SYNC}.")
    else:
        info("asm.python", python)

    # A package can be installed while its native library fails to load.
    for name, package in (("capstone", "capstone"), ("pyelftools", "elftools"), ("unicorn", "unicorn")):
        try:
            version = import_module(package).__version__
            info("asm." + name, f"{name} {version}")
        except (ImportError, AttributeError, OSError) as error:
            problem("asm." + name, f"Cannot load {name}. {error}", f"Run {SYNC}.")

    try:
        tool = assembler()
        result = subprocess.run([tool, "--version"], capture_output=True, text=True,
                                errors="replace", check=True, timeout=3)
        targets = set(re.findall(r"^\s*(\S+)\s+-\s", result.stdout, re.MULTILINE))
        required = {"x86-64", "aarch64", "riscv64"}
        missing = sorted(required - targets)
        if missing:
            problem("asm.targets", f"{tool} lacks {', '.join(missing)}.",
                    "Use an LLVM build with the x86, AArch64 and RISC-V targets.")
        else:
            version = result.stdout.strip().splitlines()[0]
            info("asm.llvm", f"{tool} ({version}) supports {', '.join(sorted(required))}.")
    except (OSError, subprocess.SubprocessError) as error:
        problem("asm.llvm", str(error), "Install LLVM and put llvm-mc on PATH.")
    return diagnostics
