# From a function call to registers

Imagine calling `pack(5, 2)`. A calling convention tells the caller
and the function where to exchange values. In the System V AMD64
convention used by the emulator, the first two integer arguments
arrive in RDI and RSI. A single integer result goes in RAX.

## Follow the destination

```asm
mov rax, rdi
add rax, rsi
ret
```

Read each instruction from the top. Intel syntax puts the destination
first. `mov` copies 5 into RAX. `add` changes RAX to 7. RDI and RSI
still hold 5 and 2 when `ret` returns control to the caller.

Try reversing the operands of `add` on paper. Which register holds 7
now? The caller still reads RAX, so it gets 5.
