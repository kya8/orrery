"""Run one small, self-contained function with the target's calling convention."""

from dataclasses import dataclass

import capstone as cs
import unicorn as uc

PAGE = 4096
CODE = 0x10000
RETURN = 0x20000
DATA_END = 0x30000
STACK_TOP = 0x40000
MASK = (1 << 64) - 1


@dataclass(frozen=True)
class Target:
    emulator: tuple[int, int]
    decoder: tuple[int, int]
    regs: dict[str, int]
    args: str
    result: str
    saved: str
    sp: str
    pc: str
    link: str = ""


def registers(module, prefix, names):
    return {name: getattr(module, f"UC_{prefix}_REG_{name.upper()}") for name in names.split()}


TARGETS = {
    "x86_64": Target(
        (uc.UC_ARCH_X86, uc.UC_MODE_64), (cs.CS_ARCH_X86, cs.CS_MODE_64),
        registers(uc.x86_const, "X86",
                  "rax rbx rcx rdx rsi rdi rbp r8 r9 r10 r11 r12 r13 r14 r15 rsp rip"),
        "rdi rsi rdx rcx r8 r9", "rax", "rbx rbp r12 r13 r14 r15", "rsp", "rip",
    ),
    "aarch64": Target(
        (uc.UC_ARCH_ARM64, uc.UC_MODE_ARM), (cs.CS_ARCH_ARM64, cs.CS_MODE_ARM),
        registers(uc.arm64_const, "ARM64", "sp pc " + " ".join(f"x{i}" for i in range(31))),
        "x0 x1 x2 x3 x4 x5 x6 x7", "x0", "x19 x20 x21 x22 x23 x24 x25 x26 x27 x28 x29",
        "sp", "pc", "x30",
    ),
    "riscv64": Target(
        (uc.UC_ARCH_RISCV, uc.UC_MODE_RISCV64), (cs.CS_ARCH_RISCV, cs.CS_MODE_RISCV64),
        registers(uc.riscv_const, "RISCV",
                  "ra sp gp tp pc t0 t1 t2 t3 t4 t5 t6 a0 a1 a2 a3 a4 a5 a6 a7 "
                  "s0 s1 s2 s3 s4 s5 s6 s7 s8 s9 s10 s11"),
        "a0 a1 a2 a3 a4 a5 a6 a7", "a0", "gp tp s0 s1 s2 s3 s4 s5 s6 s7 s8 s9 s10 s11",
        "sp", "pc", "ra",
    ),
}


def disassemble(target, code):
    listing = {}
    end = 0
    for address, size, mnemonic, operands in cs.Cs(*target.decoder).disasm_lite(code, CODE):
        offset = address - CODE
        end = offset + size
        listing[address] = (code[offset:end], f"{mnemonic} {operands}".strip())
    if end != len(code):
        raise ValueError(f"Cannot decode the instruction at {CODE + end:#x}. Check the .text section.")
    return listing


def print_trace(steps):
    for (address, instruction, before), (_, _, after) in zip(steps[:24], steps[1:]):
        changes = [f"{name}={value:#x}" for name, value in after.items()
                   if name != "flags" and before[name] != value]
        if "flags" in after and instruction.startswith(("cmp ", "test ", "sub ", "dec ")):
            flags = {"CF": 0, "ZF": 6, "SF": 7, "OF": 11}
            changes.extend(f"{name}={after['flags'] >> bit & 1}" for name, bit in flags.items())
        print(f"  {address:#x}  {instruction:<28} {' '.join(changes)}".rstrip())
    if len(steps) > 25:
        print("  ...")


def execute(target, code, listing, args, *, writable, trace, require_call, jump_targets=None):
    cpu = uc.Uc(*target.emulator)
    regs = target.regs
    cpu.mem_map(CODE, PAGE, uc.UC_PROT_READ | uc.UC_PROT_EXEC)
    cpu.mem_write(CODE, code)
    # The RISC-V backend fetches the return target before checking the stop PC.
    cpu.mem_map(RETURN, PAGE, uc.UC_PROT_EXEC)
    rw = uc.UC_PROT_READ | uc.UC_PROT_WRITE
    cpu.mem_map(STACK_TOP - PAGE, PAGE, rw)
    # Unspecified registers are deliberately nonzero and distinct.
    for index, reg in enumerate(regs.values()):
        cpu.reg_write(reg, 0x1234000000000000 + index)

    if target.link:
        cpu.reg_write(regs[target.link], RETURN)
        cpu.reg_write(regs[target.sp], STACK_TOP)
    else:
        # Simulate the return address pushed by an aligned x86-64 call.
        cpu.mem_write(STACK_TOP - 8, RETURN.to_bytes(8, "little"))
        cpu.reg_write(regs[target.sp], STACK_TOP - 8)

    values = list(args)
    data = b""
    if isinstance(values[0], list):
        data = bytes(values[0])
        values[0] = DATA_END - len(data)
        if data:
            cpu.mem_map(DATA_END - PAGE, PAGE, rw if writable else uc.UC_PROT_READ)
            cpu.mem_write(values[0], data)

            def out_of_bounds(cpu, access, address, size, value, user_data):
                raise ValueError("Access before the first input byte. Check the index.")

            if len(data) < PAGE:
                cpu.hook_add(uc.UC_HOOK_MEM_READ | uc.UC_HOOK_MEM_WRITE, out_of_bounds,
                             begin=DATA_END - PAGE, end=values[0] - 1)

    for name, value in zip(target.args.split(), values):
        cpu.reg_write(regs[name], value & MASK)
    saved = {name: cpu.reg_read(regs[name]) for name in target.saved.split()}

    def snapshot():
        state = {name: cpu.reg_read(reg) for name, reg in regs.items() if name != target.pc}
        if target.emulator[0] == uc.UC_ARCH_X86:
            state["flags"] = cpu.reg_read(uc.x86_const.UC_X86_REG_EFLAGS)
        return state

    steps = []
    called = False
    compared = False
    pending_jump = None

    def before_step(cpu, address, size, user_data):
        nonlocal called, compared, pending_jump
        if address not in listing:
            raise ValueError("Ran past the code. Return with ret on every path.")
        instruction = listing[address][1]
        if jump_targets is not None:
            # Record the next instruction actually executed on each path.
            if pending_jump is not None:
                jump_targets.setdefault(pending_jump, set()).add(address)
            if instruction.startswith("cmp "):
                compared = True
            conditional = instruction.startswith(("ja ", "jae ", "jb ", "jbe ", "je ", "jne "))
            pending_jump = address if compared and conditional else None
        if instruction.startswith("call "):
            if cpu.reg_read(regs[target.sp]) % 16:
                raise ValueError("Align rsp to 16 bytes before call.")
            called = True
        if trace and len(steps) < 25:
            steps.append((address, instruction, snapshot()))

    cpu.hook_add(uc.UC_HOOK_CODE, before_step)
    try:
        cpu.emu_start(CODE, RETURN, count=4096, timeout=1_000_000)
    except uc.UcError as error:
        pc = cpu.reg_read(regs[target.pc])
        cause = {
            uc.UC_ERR_READ_UNMAPPED: "Read outside memory. Check the pointer and loop bound.",
            uc.UC_ERR_WRITE_UNMAPPED: "Write outside memory. Check the pointer and stack.",
            uc.UC_ERR_WRITE_PROT: "Write to read-only memory. Check the destination.",
            uc.UC_ERR_FETCH_UNMAPPED: "Invalid return or jump. Check the stack and link register.",
        }.get(error.errno, str(error))
        raise ValueError(f"At {pc:#x}: {cause}") from error

    if cpu.reg_read(regs[target.pc]) != RETURN:
        raise ValueError("No return within the instruction limit. Check the loop and ret.")
    if trace:
        steps.append((None, None, snapshot()))
        print_trace(steps)

    if require_call and not called:
        raise ValueError("Keep the call to the helper in the function.")
    if cpu.reg_read(regs[target.sp]) != STACK_TOP:
        raise ValueError(f"Balance the stack. Restore {target.sp} before returning.")
    for name, value in saved.items():
        if cpu.reg_read(regs[name]) != value:
            raise ValueError(f"Restore {name} before returning.")
    output = list(cpu.mem_read(values[0], len(data))) if writable and data else []
    return cpu.reg_read(regs[target.result]), output
