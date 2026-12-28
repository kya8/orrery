# 13 · Read a RISC-V thermometer

Run `./orrery asm run 13`. The roof thermometer reports eighths of a
degree. If its reading is one unit below its bias, which whole degree
should the display show when rounded down?

## Three registers and a shift

**RV64I** is the base integer instruction set for 64-bit RISC-V.
Here the argument registers start with `a0` and `a1`. Return a result
in `a0`. The `t` registers are temporary scratch space. `zero` always
reads as zero, even if an instruction writes to it.

```asm
sub t1, a1, a0
srai t2, t1, 1
```

The subtraction writes `a1 - a0` to `t1`. The shift then writes half
of that difference, rounded down, to `t2`. Each instruction names the
destination first. The final `i` in `srai` indicates an immediate shift
count. RISC-V writes it as a plain number.

Compare `srai` with x86 `sar`. Both copy the sign bit into vacated
positions. A logical shift, `srli` or x86 `shr`, fills them with zeros.
For a value of −3 shifted right by one, the arithmetic result is −2.
In C++, integer division `-3 / 2` truncates toward zero and gives −1.

## Your edit

In `riscv64.s`, `a0` holds a signed reading and `a1` holds the signed
bias in the same units. The starter subtracts them into `t0` and
copies that difference into `a0` by adding zero. Replace the copy with
the conversion to whole degrees rounded toward negative infinity.
The difference fits in 64 signed bits.

Run `./orrery asm check 13`. Inspect `./orrery asm lint 13`. You may
see an alias for an instruction. For example, `ret` jumps to the
address in `ra`, the return address register.
