# 05 · Compare unsigned times

Will a 240-tick exposure fit in a 240-tick slot? Run
`./orrery asm run 05` and compare that call with the one just over
budget. The scheduler needs a yes or no for each call.

## Follow both paths

`cmp rdi, rsi` sets processor flags as if it had subtracted RSI from RDI.
It leaves both operands intact. A conditional jump reads the flags and
either transfers control to a label or continues with the next line.

For example, this code returns the smaller of two unsigned counters.

```asm
mov rax, rdi
cmp rdi, rsi
jbe .done
mov rax, rsi
.done:
ret
```

For inputs 4 and 7 the jump skips the second copy. For 7 and 4 it falls
through and replaces the result. With equal counters either copy works.

For unsigned values, read each jump as a question about the first operand
of `cmp` relative to the second.

- `jb` jumps if below, `jbe` if below or equal.
- `ja` jumps if above, `jae` if above or equal.

After `cmp`, the carry flag (CF) tells you whether the subtraction
needed a borrow. For 4 minus 7, CF is 1. For 7 minus 7, CF is 0 and
the zero flag (ZF) is 1. A `jbe` takes the jump in either case.

## Your edit

In `x86_64.s`, compare duration in RDI with budget in RSI. Both are
64-bit unsigned tick counts. Return exactly 1 in RAX if the duration fits,
including an exact fit. Return 0 otherwise. Use `cmp` and a conditional
jump to choose the result. Each path must reach a `ret`. The check
looks for both paths through the same jump across the examples.

Run `./orrery asm check 05`. Read the disassembly with
`./orrery asm lint 05`. For a duration one tick below the budget,
which instruction runs immediately after the conditional jump?
