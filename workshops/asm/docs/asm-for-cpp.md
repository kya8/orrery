# Assembly for a C++ programmer

[Course map](../README.md#course-map) · [Tracing and debugging](tooling.md)

Two neighboring pixels measure 200 and 101. A camera averages them,
rounding down. Would you expect the intermediate sum to fit in a pixel?
Where would you look for it in a debugger if the compiler gave it no name?

Use the [blend demo](../demos/blend/README.md) to follow that value across
three processors. Run `./orrery asm demo blend` from the repository root.

## Start with the function boundary

Here is a C++ model of the demo. Both arguments are in the range 0–255.
The wide types describe the registers the caller supplies.

```cpp
#include <cstdint>

std::uint64_t blend(std::uint64_t left, std::uint64_t right)
{
    const auto sum = left + right;
    return sum / 2;
}
```

A calling convention tells independently compiled functions where to
find their arguments and where to leave a result. Orrery plays the part
of the caller. Each assembly file gives its entry point the label
`observe`. The name `blend` above describes the calculation.

On x86-64, this workshop uses the System V AMD64 convention on every
host. For the integer and pointer inputs here, read `rdi`, `rsi`, `rdx`,
`rcx`, `r8`, then `r9` in order. Look for the return value in `rax`.
The register names follow the emulated target even on an Arm laptop.

## Track the last use of a value

Read the [x86-64 implementation](../demos/blend/x86_64.s) in Intel syntax.
The destination comes first.

```asm
lea rax, [rdi + rsi]
shr rax, 1
ret
```

1. `lea` computes an address expression without reading memory. Here
   the inputs are numbers and the arithmetic produces 301 in `rax`.
2. `shr` shifts in zeros from the left. The discarded bit is the
   remainder of unsigned division by two. Now `rax` holds 150.
3. `ret` transfers control back to the caller. The caller already knows
   which register holds the result.

At the shift, the old sum has reached its last use. Reusing its register
is safe even though the C++ variable was `const`. A C++ variable can live
in several places over time, and a register can hold several successive
values. You can often read optimized code by asking which values still
have a future use at each instruction.

## Translate the same data flow

The [Arm64 version](../demos/blend/aarch64.s) uses AArch64 instructions.

```asm
add x0, x0, x1
lsr x0, x0, #1
ret
```

The [RISC-V version](../demos/blend/riscv64.s) uses RV64I instructions.

```asm
add a0, a0, a1
srli a0, a0, 1
ret
```

Each `add` names a destination and two sources. The first argument
register doubles as the result register. The original left pixel has
no further use after the addition. Imagine the caller also wanted the
difference between the average and the original left pixel. Which input
would you keep in a separate register until after the shift?

## Recover the type from the operations

The largest sum of two bytes is 510. In C++, two `std::uint8_t` operands
undergo integer promotion before addition. The promoted sum fits in
`int`. Storing that sum back into an unsigned byte would discard bit 8.

Do the same experiment on paper. The sum 301 is `0x12d`. Truncate it
to eight bits and you have `0x2d`, or 45. Halving now produces 22.
A wide addition followed by the shift gives 150. The order of conversion
and arithmetic matters even when the final value fits in one byte.

Now suppose a 32-bit calculation produces `0x80000000`. What does a
subsequent 64-bit instruction read?

- Writing `eax` clears the high half of `rax`. Writing `ax` or `al`
  replaces only that smaller part. Try both writes on paper with the
  camera tag in [lesson 03](../exercises/03-widths/lesson.md).
- Writing `w0` on Arm clears the high half of `x0`. The full value is
  `0x0000000080000000`.
- On RV64, an `addw` takes a 32-bit result and sign-extends it to the
  whole register. The full value is `0xffffffff80000000`.

For a signed calculation, also check the C++ preconditions. A machine
addition can discard a carry. In C++, unsigned arithmetic wraps, while
overflow of a signed addition is undefined. Use an unsigned type of the
intended width when modeling a wrapping counter.

## Read a comparison in two ways

A detector encodes the same bits as either a raw count or a signed
correction. Compare `0x80000000` with 1 at 32-bit width. As an unsigned
count the first value is larger. As a signed correction it is smaller.

On x86, `cmp` sets flags from a subtraction and leaves the inputs alone.
The low 32 bits of this subtraction are `0x7fffffff`.

- The carry flag CF is clear because the unsigned subtraction needed no
  borrow. The zero flag ZF is clear. An unsigned `ja` would jump.
- The sign flag SF is clear, but signed subtraction overflowed the
  32-bit range. OF is set. A signed `jl` would jump because SF and OF
  differ. Using the sign bit alone would give the wrong answer.

On Arm, `cmp` also sets flags. After subtraction its carry flag means
**no borrow**, the opposite polarity of x86 CF. On RV64I a branch such
as `bltu` compares its two operands directly. When translating a loop,
write down the relation you want before choosing an instruction.

Try [lesson 05](../exercises/05-budget/lesson.md) and
[lesson 06](../exercises/06-signed/lesson.md) together. Would `jl` and
`jb` agree if both inputs were between 0 and 100?

## Give a pointer a range

A C++ `std::span` pairs a view of storage with a length. Think of the
first two inputs to the [peak demo](../demos/peak/README.md) that way.
Orrery passes the address and count separately. The count is measured
in pixels, and this camera stores one byte per pixel.

Compare two expressions involving the same address.

```asm
lea rdx, [rdi + 3]
movzx ecx, byte ptr [rdi + 3]
```

The first computes a pointer. The second reads the fourth byte and
zero-extends it. A three-byte array permits a pointer just past its
last element. Dereferencing that pointer would go outside the array.

For [multi-byte samples](../exercises/07-samples/lesson.md), separate
three decisions. How many bytes separate samples? How many bytes does
one load read? Which byte contributes the least significant bits?
The assembly instructions make these choices visible. When translating
back to C++, remember that a byte buffer may lack the alignment and
object lifetime required for a typed pointer dereference.

## Decide what must survive a call

A compiler may keep a value in a preserved register, save it on the
stack or recompute it. The question is what the caller still needs
after the callee has finished.

In [lesson 10](../exercises/10-stack/lesson.md), draw a line across
the page at the call. List the values needed on both sides, including
any register values owed to the outer caller.

On x86-64 the call pushes a return address. On Arm a branch with link
writes the return address into `x30`. A conventional RV64 call writes it
into `ra`. A second call can overwrite the first link, so a function
that needs to return afterward must keep the original link somewhere
safe. Look at the three blend routines again. Why can each one return
without explicitly saving an incoming return address?

Continue with [Tracing and debugging assembly](tooling.md) to match
these predictions to the instructions Orrery executes.
