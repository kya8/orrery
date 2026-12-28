# 08 · Sum a row of pixels

The guide camera sends one unsigned byte per pixel. Run
`./orrery asm run 08`. Why does a single bright pixel work while a row
of two pixels loses its second reading?

For a step-by-step reading of this starter's machine code and register
trace, open `./orrery asm docs tooling`.

## Build a loop from branches

Think of a C++ loop with a test before its body. Each trip through the
loop has to make progress toward the exit. For example, this countdown
runs the body exactly as many times as the starting value in `rcx`.

```asm
.Ltop:
    cmp rcx, 0
    je .Lend
    dec rcx
    jmp .Ltop
.Lend:
```

`je` jumps on equality, when the zero flag is set. Its opposite `jne`
jumps when the flag is clear. `dec` subtracts one and `inc` adds one.
An unconditional `jmp` repeats the test. Checking first also handles
a count of zero.

The starter counts up instead. At `.Lnext`, `rcx` is the number of
pixels already processed and `rax` is their sum. The unsigned branch
`jae` exits when the index reaches or exceeds the count. A zero byte
contributes nothing, but it still occupies a position in the row.

## Your edit

Complete the loop in `x86_64.s`. Sum the first `rsi` bytes starting at
the address in `rdi`. The count fits the supplied row. Return the sum
in `rax` and leave the pixels unchanged. An empty row must return zero
without reading memory.

Run `./orrery asm check 08`. Trace the sum for 255, 2 and 255. How wide
should the accumulation be if a single pixel already fills eight bits?
