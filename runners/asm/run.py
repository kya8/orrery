"""Orrery assembly runner. Assemble a flat function and run its example calls."""

from io import BytesIO
import json
from pathlib import Path
import shutil
import subprocess
import sys

try:
    from elftools.elf.elffile import ELFFile
    from machine import MASK, PAGE, TARGETS, disassemble, execute
except ImportError as error:
    sys.exit(f"error: {error}. Install the runner with uv sync --locked --project runners/asm")


def assembler():
    if tool := shutil.which("llvm-mc"):
        return tool
    if sys.platform == "darwin":
        for prefix in ("/opt/homebrew", "/usr/local"):
            if tool := shutil.which("llvm-mc", path=f"{prefix}/opt/llvm/bin"):
                return tool
    raise ValueError("Install LLVM and put llvm-mc on PATH. See workshops/asm/README.md.")


def assemble(source):
    command = [assembler(), "-triple=" + source.stem, "-filetype=obj", "-o", "-", source]
    result = subprocess.run(command, stdout=subprocess.PIPE, timeout=10)
    if result.returncode:
        sys.exit(result.returncode)
    obj = ELFFile(BytesIO(result.stdout))
    text = obj.get_section_by_name(".text")
    symbols = obj.get_section_by_name(".symtab")
    entry = symbols.get_symbol_by_name("observe") if symbols else None
    if not entry or entry[0]["st_shndx"] != obj.get_section_index(".text") or entry[0]["st_value"]:
        raise ValueError("Start the .text section with the label observe:.")
    if not 0 < text.data_size <= PAGE:
        raise ValueError(f"Use between 1 and {PAGE} bytes of code in .text.")
    if any(section["sh_type"] in {"SHT_REL", "SHT_RELA"} and section["sh_info"] == entry[0]["st_shndx"]
           for section in obj.iter_sections()):
        raise ValueError("Unresolved address. Use local labels in .text and check their spelling.")
    return text.data()


def format_result(value, signed):
    return value - (1 << 64) if signed and value >= 1 << 63 else value


def exercise(source, examples, action):
    target = TARGETS[source.stem]
    code = assemble(source)
    listing = disassemble(target, code)
    print(f"{source.name}  |  {len(code)} code bytes  |  result in {target.result}")
    if action == "lint":
        for address, (raw, instruction) in listing.items():
            print(f"  {address:#x}  {raw.hex(' '):<29} {instruction}")
        return

    checking = action in {"check", "check-demo"}
    inputs = examples["inputs"]
    cases = examples["cases"]
    if not cases or not 0 < len(inputs) <= len(target.args.split()):
        raise ValueError("Provide input names and at least one example in cases.json.")
    signed = examples.get("signed", False)
    jump_targets = {} if checking and examples.get("require_cmp_jump") else None
    for index, case in enumerate(cases):
        args = case["args"]
        writable = "expect_bytes" in case
        if len(args) != len(inputs):
            raise ValueError("Check the arguments and input names in cases.json.")
        buffer = isinstance(args[0], list)
        if buffer and len(args[0]) > PAGE:
            raise ValueError(f"Use at most {PAGE} input bytes.")
        if writable and (not buffer or len(args[0]) != len(case["expect_bytes"])):
            raise ValueError("Provide one expected byte per input byte.")
        if not all(isinstance(v, int) for v in (args[1:] if buffer else args)):
            raise ValueError("Use integer arguments. Only the first may be a byte array.")
        call = ", ".join(f"{name}={v}" for name, v in zip(inputs, args))
        trace = not checking and index == 0
        if trace:
            print("Trace of the first call")
            for reg, name, value in zip(target.args.split(), inputs, args):
                print(f"  {reg}  {name}={value}")
        try:
            result, data = execute(target, code, listing, args, writable=writable, trace=trace,
                                   require_call=checking and examples.get("require_call", False),
                                   jump_targets=jump_targets)
        except ValueError as error:
            raise ValueError(f"{error}\n  {call}") from error
        expected = case["expect"]
        actual = format_result(result, signed)
        line = f"{call} -> {examples['result']}={actual}"
        if writable:
            line += f", bytes={data}"
        if not checking:
            print(line)
        elif result != (expected & MASK) or data != case.get("expect_bytes", []):
            want = f"Expected {examples['result']}={expected}"
            if writable:
                want += f", bytes={case['expect_bytes']}"
            raise ValueError(f"{case['message']}\n  {line}\n  {want}")
    if jump_targets is not None and not any(len(targets) > 1 for targets in jump_targets.values()):
        raise ValueError("Use cmp and a conditional jump that follows both paths across the examples.")
    if checking:
        print(f"{len(cases)} calls passed.")


def main():
    action, _, _, folder, _ = sys.argv[1:]
    if action not in {"check", "check-demo", "lint", "run", "demo"}:
        raise ValueError(f"Unknown action {action}")
    directory = Path(folder)
    examples = json.loads((directory / "cases.json").read_text(encoding="utf-8"))
    sources = [directory / f"{arch}.s" for arch in TARGETS]
    present = [source for source in sources if source.is_file()]
    if not present:
        raise ValueError("Expected x86_64.s, aarch64.s or riscv64.s.")
    for source in present:
        exercise(source, examples, action)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, TypeError, KeyError, OSError, subprocess.TimeoutExpired) as error:
        sys.exit(f"error: {error}")
