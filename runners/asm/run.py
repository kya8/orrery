"""Orrery assembly runner. Assemble a flat function and run its example calls."""

from contextlib import redirect_stderr, redirect_stdout
from io import BytesIO, StringIO
import json
import os
from pathlib import Path
import re
import subprocess
import sys

if sys.argv[1:2] == ["doctor"]:
    sys.dont_write_bytecode = True

from toolchain import SYNC, assembler, doctor

ACTIONS = ["check", "run", "lint", "demo", "check-demo"]


class LessonFailure(ValueError):
    """A learner's program was rejected by a working toolchain."""

    def __init__(self, code, details, **fields):
        super().__init__(details)
        self.diagnostic = dict(severity="error", code=code, message=details.splitlines()[0], **fields)


def assemble(source, diagnostics):
    from elftools.elf.elffile import ELFFile
    from machine import PAGE

    command = [assembler(), "-triple=" + source.stem, "-filetype=obj", "-o", "-", source]
    result = subprocess.run(command, stdout=subprocess.PIPE, timeout=10,
                            stderr=subprocess.PIPE if diagnostics is not None else None)
    if result.stderr:
        log = result.stderr.decode(errors="replace")
        sys.stderr.write(log)
        pattern = r"^(.+):([1-9]\d*):([1-9]\d*): (error|warning|note): (.+)$"
        for match in re.finditer(pattern, log, re.MULTILINE):
            file, line, column, level, message = match.groups()
            diagnostics.append(dict(severity="info" if level == "note" else level, code="asm.assemble",
                                    message=message.strip(), file=Path(file).name,
                                    line=int(line), column=int(column)))
    result.check_returncode()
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


def exercise(source, examples, action, diagnostics):
    from machine import MASK, PAGE, TARGETS, disassemble, execute

    target = TARGETS[source.stem]
    try:
        code = assemble(source, diagnostics)
        listing = disassemble(target, code)
    except ValueError as error:
        raise LessonFailure("asm.instructions", str(error), file=source.name) from error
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
        if checking and (not isinstance(case.get("message"), str) or not case["message"].strip()):
            raise ValueError(f"Provide a diagnostic message for case {index + 1} in cases.json.")
        if len(args) != len(inputs):
            raise ValueError("Check the arguments and input names in cases.json.")
        buffer = isinstance(args[0], list)
        if buffer and len(args[0]) > PAGE:
            raise ValueError(f"Use at most {PAGE} input bytes.")
        if buffer and not all(isinstance(v, int) and 0 <= v <= 255 for v in args[0]):
            raise ValueError("Use only byte values in the input buffer.")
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
            raise LessonFailure("asm.execute", f"{error}\n  {call}", file=source.name,
                                hint=f"Trace the call with {call}.") from error
        expected = case["expect"]
        value = result - (1 << 64) if signed and result >= 1 << 63 else result
        actual = f"{examples['result']}={value}"
        if writable:
            actual += f", bytes={data}"
        line = f"{call} -> {actual}"
        if not checking:
            print(line)
        elif result != (expected & MASK) or data != case.get("expect_bytes", []):
            want = f"{examples['result']}={expected}"
            if writable:
                want += f", bytes={case['expect_bytes']}"
            raise LessonFailure("asm.result", f"{case['message'].strip()}\n  {line}\n  Expected {want}",
                                file=source.name, expected=want, actual=actual,
                                hint=f"Trace the call with {call}.")
    if jump_targets is not None and not any(len(targets) > 1 for targets in jump_targets.values()):
        raise LessonFailure("asm.branch", "Use cmp and a conditional jump that follows both paths "
                            "across the examples.", file=source.name)
    if checking:
        print(f"{len(cases)} calls passed.")


def main(diagnostics=None):
    from machine import TARGETS

    action, _, _, folder, _ = sys.argv[1:]
    if action not in ACTIONS:
        raise ValueError(f"Unknown action {action}")
    directory = Path(folder)
    examples = json.loads((directory / "cases.json").read_text(encoding="utf-8"))
    sources = [directory / f"{arch}.s" for arch in TARGETS]
    present = [source for source in sources if source.is_file()]
    if not present:
        raise ValueError("Expected x86_64.s, aarch64.s or riscv64.s.")
    for source in present:
        exercise(source, examples, action, diagnostics)


def report(action):
    output = StringIO()
    diagnostics = []
    status = "passed"
    summary = "Assembly listing ready." if action == "lint" else "Assembly checks passed."
    with redirect_stdout(output), redirect_stderr(output):
        try:
            if action == "doctor":
                diagnostics = doctor()
                summary = "Assembly toolchain ready."
                if any(d["severity"] == "error" for d in diagnostics):
                    status = "error"
            else:
                main(diagnostics)
        except LessonFailure as error:
            status = "failed"
            diagnostics.append(error.diagnostic)
            print(f"error: {error}")
        except json.JSONDecodeError as error:
            status = "error"
            diagnostics.append(dict(severity="error", code="asm.cases", message=error.msg,
                                    file="cases.json", line=error.lineno, column=error.colno))
            print(f"error: {error}")
        except subprocess.CalledProcessError as error:
            if error.returncode == 1 and any(d["severity"] == "error" for d in diagnostics):
                status = "failed"
            else:
                status = "error"
                diagnostics.append(dict(severity="error", code="asm.llvm", message=str(error)))
        except Exception as error:
            status = "error"
            if isinstance(error, ImportError):
                diagnostics.append(dict(severity="error", code="asm.dependencies",
                                        message=str(error), hint=f"Run {SYNC}."))
            else:
                diagnostics.append(dict(severity="error", code="asm.runner",
                                        message=str(error) or type(error).__name__))
            print(f"error: {error}")
    if status != "passed":
        summary = next(d["message"] for d in diagnostics if d["severity"] == "error")
    result = dict(protocol=2, status=status, summary=summary, diagnostics=diagnostics, output=output.getvalue())
    if action == "doctor":
        result["actions"] = ACTIONS
    print(json.dumps(result))
    return {"passed": 0, "failed": 1, "error": 2}[status]


if __name__ == "__main__":
    action = sys.argv[1] if len(sys.argv) > 1 else ""
    if os.getenv("ORRERY_PROTOCOL") == "2" and action not in {"run", "demo"}:
        sys.exit(report(action))
    try:
        main()
    except ImportError as error:
        sys.exit(f"error: {error}. Install the runner with {SYNC}")
    except subprocess.CalledProcessError as error:
        sys.exit(error.returncode)
    except (ValueError, TypeError, KeyError, OSError, subprocess.TimeoutExpired) as error:
        sys.exit(f"error: {error}")
