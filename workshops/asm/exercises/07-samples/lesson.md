# 07 · Read a camera sample

Run `./orrery asm run 07`. The sensor sends the bytes 52 and 18 for the
first pixel. The starter reports a brightness of 52. Where did the rest
of the reading go?

## Address and width

Each sample is an unsigned 16-bit integer. On x86, a **word** is two
bytes. The machine is **little-endian**. The byte at the lower address
holds the low eight bits. A word with bytes 7 and 1 in memory has the
value 7 + 1 × 256, or 263. One word load combines the bytes for you.

In C++, indexing a pointer scales the index by the size of the element.
In assembly you specify the scale yourself. For an array of four-byte
integers, the load might look like this.

```asm
mov eax, dword ptr [rdi + rsi*4]
```

The brackets mean to read memory at the computed address. The scale
locates the element. The size before `ptr` determines how much to read.
A smaller load can use `movzx` to fill the rest of the destination with
zero bits. Writing `eax` also clears the upper half of `rax`.

## Your edit

In `x86_64.s`, return the unsigned sample at the zero-based index in
`rsi`. The pointer in `rdi` addresses the first byte of the row. The
index is valid. Read exactly two bytes and leave the row unchanged.

Run `./orrery asm check 07`. Then inspect `./orrery asm lint 07`. Which
part of the instruction would change if each sample were only one byte?
