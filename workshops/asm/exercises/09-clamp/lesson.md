# 09 · Cap bright pixels in place

A bright star can overwhelm the guide camera display. Run
`./orrery asm run 09`. The starter counts one change in the first row.
Did the display buffer actually change?

## Store through a pointer

A register holds a copy of a loaded value. Assigning to the copy works
like assigning to a local C++ variable initialized from `*pixel`. To
change what the caller sees, write through the pointer.

```asm
mov al, byte ptr [rdi + 1]
mov byte ptr [rdi + 2], al
```

These instructions copy one byte from the second pixel to the third.
In Intel syntax the destination comes first. Putting a memory operand
there makes the second instruction a **store**. A wider store could
overwrite neighboring pixels.

The starter walks a writable row with a pointer and a remaining count.
Each trip advances `rdi` by one byte and decrements `rsi`. The final
`jne` reads the zero flag updated by `dec`. Comparing `cl` with `dl` earlier
in the loop uses only the low eight bits of each register.

## Your edit

In `x86_64.s`, cap the first `rsi` bytes at the address in `rdi`. The
unsigned limit in `rdx` ranges from 0 to 255. Replace each value above
the limit with the limit itself. Return the number of changed pixels in
`rax`. Preserve all other bytes, including any beyond the count.

Run `./orrery asm check 09`. For a limit of 100, predict what would
happen to a pixel of 255 if you replaced `jbe` with `jle`.
