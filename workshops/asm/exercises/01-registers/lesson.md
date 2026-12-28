# 01 · Return a station ID

Run `./orrery asm run 01`. The observatory asks four stations to identify
themselves. Why does each one answer with zero?

## Read your first function

Imagine a C++ function that takes a `std::uint64_t` and returns it
unchanged. In assembly you choose which instructions carry out that work.
A register is a small storage location in the processor. The registers
we'll use here each hold 64 bits.

Open `x86_64.s` and read it from the top.

- `.intel_syntax noprefix` asks the assembler to accept Intel syntax with
  bare register names. `.text` selects the section for machine code.
- `observe:` labels the start of the function. A `#` begins a comment.
- `mov rax, 0` copies the constant zero into the register RAX. Intel
  syntax puts the destination first, then the source.
- `ret` returns control to the caller. The caller reads the result in RAX.

The caller and function need a shared rule for passing values. This
workshop uses the System V AMD64 calling convention. The first four
integer arguments arrive in RDI, RSI, RDX and RCX, in that order.
For example, a function that returns its second argument could use

```asm
mov rax, rsi
ret
```

A register copy leaves the source intact. Only the promised inputs are
ready to use. Other registers may contain leftovers from earlier work.

## Your edit

In `x86_64.s`, change the `mov` so that `observe` returns the station ID
from its first and only argument. Keep the directives, label and `ret`.

Run `./orrery asm check 01`. Then try `./orrery asm lint 01` to see the
disassembly. Which lines in your file actually became instructions?
