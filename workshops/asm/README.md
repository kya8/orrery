# x86-64 assembly with Arm and RISC-V

Write the routines that read a camera sensor, steer a telescope and
schedule exposures. The course assumes you know C++ and have never
written assembly. Each lesson starts with a working function that
gets something wrong.

Read [Assembly for a C++ programmer](docs/asm-for-cpp.md) or
[Tracing and debugging assembly](docs/tooling.md). Press **i** in the
workshop to browse the guides or run `./orrery asm docs` from the
repository root.

## Set up the assembler and emulator

Follow the [Orrery setup guide](../../README.md#start-learning), then
install LLVM with `llvm-mc`, Python 3.10+ and `uv`. Use an LLVM build
with the x86, AArch64 and RISC-V targets. You can check the registered
targets with `llvm-mc --version`. The runner searches `PATH` and the
standard Homebrew LLVM directories on macOS.

Install the [pinned dependencies](../../runners/asm/pyproject.toml)
once, then try the same calculation on three CPUs.

```sh
uv sync --locked --project runners/asm
./orrery asm demo blend
./orrery asm
```

LLVM assembles real instructions. Capstone decodes the bytes and Unicorn
executes them locally. You can run all three targets on one computer.
No cross-linker, guest OS or remote host is needed. The emulator needs
permission to generate executable code (JIT). If a restricted shell
blocks it, use a regular terminal.

## Read a trace

Try the first exercise before editing `x86_64.s`.

```sh
./orrery asm lint 01
./orrery asm run 01
./orrery asm check 01
```

- `lint` shows addresses, instruction bytes and disassembly. Compare
  this listing with your source to find out what the assembler encoded.
- `run` traces the first call for up to 24 instructions and prints
  every result. The right column shows changed registers in hexadecimal.
  On x86, look for the carry, zero, sign and overflow flags after `cmp`.
- `check` reports the first failing input and what the caller expected.
  In lesson 01, replacing the constant with a different constant works
  for only one station. Which register changes on each call?

Each call starts with fresh registers, a stack and any supplied bytes.
The function starts at `observe:` in `.text`. Use local labels and return
with `ret`. The runner checks stack balance and preserved integer
registers, guards the input buffer and stops runaway loops. It provides
no operating system services or external functions.

## Course map

### x86-64 in Intel syntax

Use the System V AMD64 calling convention on every host. The first
integer arguments arrive in RDI, RSI, RDX and RCX. Return a value in RAX.

1. [Return a station ID](exercises/01-registers/lesson.md) with `mov`.
2. [Time an exposure](exercises/02-exposure/lesson.md) with `imul` and `add`.
3. [Replace a camera tag](exercises/03-widths/lesson.md) one byte at a time.
4. [Decode a channel](exercises/04-fields/lesson.md) with a shift and mask.
5. [Compare unsigned times](exercises/05-budget/lesson.md) using flags.
6. [Choose the colder probe](exercises/06-signed/lesson.md) below zero.
7. [Read a camera sample](exercises/07-samples/lesson.md) from two bytes.
8. [Sum a row of pixels](exercises/08-sum/lesson.md) in a loop.
9. [Cap bright pixels in place](exercises/09-clamp/lesson.md) with stores.
10. [Keep a value across a call](exercises/10-stack/lesson.md) on the stack.

### Arm and RISC-V

Compare a shifted operand on Arm with a separate shift on RISC-V.
Notice how the first argument register doubles as the return register.

11. [Steer the mount on Arm](exercises/11-guide/lesson.md) with AArch64.
12. [Count hot pixels](exercises/12-hot-pixels/lesson.md) with `ldrb`.
13. [Read a RISC-V thermometer](exercises/13-thermometer/lesson.md) on RV64I.
14. [Find a clear window](exercises/14-clear-window/lesson.md) with `bgeu`.

### Back to x86-64

15. [Fit a night into the queue](exercises/15-capstone/lesson.md).
    Decode packed blocks, skip cancellations and stop before an overrun.

## Demos

- [One blend, three CPUs](demos/blend/README.md) compares registers,
  instruction encodings and rounding. Press **b** in the workshop.
- [Brightest pixel](demos/peak/README.md) tracks a running maximum with
  a conditional move. Try **m** after lesson 08.
