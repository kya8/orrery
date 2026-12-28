# 03 · Replace a camera tag

Run `./orrery asm run 03`. The first two records have different high
bits. After tagging them, the camera expects the same result for both.
Which parts of a register can you update independently?

## One register, several widths

RAX, EAX, AX and AL refer to overlapping parts of one register. Bit zero
is the least significant bit. Each hexadecimal digit represents four bits.

- Writing `rax` replaces all 64 bits.
- Writing `eax` replaces bits 0–31 and clears bits 32–63.
- Writing `ax` replaces bits 0–15 and keeps bits 16–63.
- Writing `al` replaces bits 0–7 and keeps bits 8–63.

Predict the result of these writes in order.

```asm
mov rax, -1
mov eax, 0x12345678
mov al, 0xab
```

The first instruction sets every bit. Writing EAX zero-extends the value
to 64 bits. Writing AL then replaces just the last two hex digits. The
final value of RAX is `0x00000000123456ab`.

## Your edit

In `x86_64.s`, build a tagged record in RAX. Start with the low 32 bits
of RDI and clear the upper 32 bits. Then replace the lowest byte with the
low byte of the camera number in RSI. Preserve record bits 8 through 31.
The names you need for the sources are EDI and SIL.

Run `./orrery asm check 03`. In the first case, record `0x1234` and tag
`0x56` should produce `0x1256`. What would reversing the two writes do?
