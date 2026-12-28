# 14 · Find a clear window

The camera needs two consecutive clear minutes. Run `./orrery asm run 14`.
In the first forecast the cloud readings are 10, 70, 12 and 14. A clear
minute scores below 20. Why is minute zero too early to open the roof?

## A branch that compares its own inputs

An x86 loop often uses `cmp` and then `jb`. A RISC-V conditional branch
compares two registers directly. There are no condition flags to save
between the comparison and the jump.

```asm
lbu t3, 2(a0)
bltu t3, a2, .Lclear
```

The byte offset in `2(a0)` selects the third byte. The pointer stays
put. `lbu` zero-extends a byte, so a cloud reading of 255 remains 255.
`bltu` compares two unsigned values and jumps if the first is smaller.
Its complement `bgeu` can skip values greater than or equal to a limit.

In the starter, `t0` is the current index and `a0` points at its byte.
The guard compares the **second** index with the length before either
load. The jump back uses `jal zero, .Lpair`. It discards the link by
writing to `zero`, leaving the caller's return address in `ra` intact.

## Your edit

Finish `riscv64.s`. The arguments are a pointer to unsigned bytes in
`a0`, a length in `a1` and a limit from 0 to 255 in `a2`.

1. Return the first zero-based index whose byte and following byte are
   both strictly below the limit. Check overlapping pairs.
2. Return the length when no pair qualifies, including lengths zero
   and one. Stay inside the first `a1` bytes and leave the input intact.

Run `./orrery asm check 14`. For the second forecast, trace `t0` and
the byte under `a0` each time you arrive at `.Lpair`. When can the
second byte of one pair become the first byte of the next?
