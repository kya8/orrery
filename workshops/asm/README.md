# x86-64 assembly with Arm and RISC-V

Write routines that read a camera sensor, steer a telescope and schedule
exposures. The course assumes you know C++ and have never written
assembly. Each starter runs but gets something wrong.

[Assembly for a C++ programmer](docs/asm-for-cpp.md) ·
[Tracing and debugging assembly](docs/tooling.md)

## Set up the assembler and emulator

Follow the [launcher setup](../../README.md#start-learning). Install
Python 3.10+, `uv` and LLVM with `llvm-mc` and the x86, AArch64 and
RISC-V targets. Orrery checks `PATH` and standard Homebrew LLVM
directories on macOS. Install the [pinned dependencies][deps] once,
then check the tools and start the workshop.

```sh
uv sync --locked --project runners/asm
./orrery asm doctor
./orrery asm
```

LLVM assembles the instructions, Capstone decodes them and Unicorn
executes them locally. Use a terminal that permits JIT execution.
Try `./orrery asm demo blend` to exercise all three architectures.

[deps]: ../../runners/asm/pyproject.toml

## Read a trace

Before editing `x86_64.s`, compare the listing, execution and first
failing input. In lesson 01, why would replacing the constant with a
different constant work for just one station?

```sh
./orrery asm lint 01
./orrery asm run 01
./orrery asm check 01
```

Each call starts at `observe:` in `.text` with fresh registers, a stack
and any supplied bytes. Use local labels and return with `ret`. The
emulator provides no operating system services or external functions.
Follow the [pixel loop](docs/tooling.md#get-a-listing-you-can-annotate)
to read the flags, inspect memory and diagnose a failing case.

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
