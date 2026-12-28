# 06 · Choose the colder probe

The east probe reads −7 and the west probe reads 2. Which number would
an unsigned comparison pick as the minimum? Run `./orrery asm run 06`
and find a case where returning the east reading fails.

## Same bits, different order

A register contains bits. The instruction you choose determines how to
interpret them. For instance, 64 one bits represent −1 as a signed
two's-complement integer and the largest possible `std::uint64_t` as an
unsigned integer.

`cmp` sets the same flags either way. Choose the jump that matches the
ordering you need. For example, these instructions branch when the first
signed reading is greater than the second.

```asm
cmp rdi, rsi
jg .warmer
```

- For less than, use `jl` for signed or `jb` for unsigned.
- For greater than, use `jg` for signed or `ja` for unsigned.
- Append `e` to include equality, as in `jle` or `jbe`.

Signed jumps account for overflow in the subtraction behind `cmp`.
For example, subtracting 1 from the most negative signed value wraps
to a positive bit pattern. Looking at its sign alone would mislead you.
`jl` jumps when the sign flag (SF) and overflow flag (OF) differ.

## Your edit

In `x86_64.s`, return the colder of two signed 64-bit readings in RAX.
RDI holds the east reading and RSI holds the west reading. The starter
already copies the east reading. Keep it if it is lower or equal.
Otherwise replace it with the west reading.

Run `./orrery asm check 06`. Try the corresponding unsigned jump for one
run and predict which examples change. Restore the signed jump afterward.
