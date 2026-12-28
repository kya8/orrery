# 11 · Steer the mount on Arm

Run `./orrery asm run 11`. The mount starts at step 96. Each tick from
the guide camera means four motor steps. Where should three ticks put it?

## A shifted operand

This lesson uses Arm's 64-bit execution state, **AArch64**. The first
two integer arguments arrive in `x0` and `x1`. The caller looks in `x0`
for the result. The return address lives in the link register `x30`.
A **leaf function** makes no further calls. Here it can return with
`ret` without touching the stack.

In Intel syntax for x86, `sub rax, rdx` updates the first operand. An
AArch64 subtraction names a destination and two inputs separately.

```asm
sub x5, x3, x4, lsl #1
```

This computes `x3 - 2 * x4` in `x5`. The logical shift left (`lsl`)
scales the last input and leaves `x4` intact. The `#` marks a constant.
An `add` can use the same shifted operand. Compare this with the
scaled index in the x86 load from lesson 07.

As with writing `eax` on x86, writing the 32-bit view `w0` clears the
upper half of the full register. A small negative result can turn into
a large positive one when the caller reads all 64 bits.

## Your edit

Change the addition in `aarch64.s`. The signed starting position is in
`x0`, the signed correction in ticks is in `x1`. Return the new position
in motor steps. All the examples fit in a signed 64-bit integer.

Run `./orrery asm check 11` and inspect `./orrery asm lint 11`. Can you
spot the scale in the disassembly? Try a starting position of 10 and
four ticks in reverse on paper, then compare with the second example.
