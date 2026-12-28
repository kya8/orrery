# 02 · Time an exposure

The camera spends five seconds opening the dome, then takes three
20-second frames. How long does the session last? Compare your answer
with `./orrery asm run 02`.

## Build a result one instruction at a time

An instruction can read and overwrite the same register. For example,
suppose RDI holds a box count and RSI holds the number of filters per
box. The station has two spare filters on the shelf.

```asm
mov rax, rdi
imul rax, rsi
add rax, 2
```

The two-operand form of `imul` multiplies the destination by the source
and writes the low bits of the product back to the destination. Here RAX
holds 64 bits. The low 64 bits are the same for signed and unsigned
multiplication. `add` works like `+=` and accepts either a register or a
small constant as its source.

Trace RAX after each line for four boxes of six filters. You should get
4, then 24, then 26. The spare filters count once for the whole shelf.

## Your edit

Finish `x86_64.s`. RDI holds the frame count, RSI the seconds per frame
and RDX the one-time setup in seconds. Return `frames * seconds + setup`
in RAX, even if the frame count is zero. Use 64-bit registers throughout.
As with C++ `std::uint64_t`, keep the low 64 bits if the total wraps.

Run `./orrery asm check 02`. For the last case, both factors are 2 to
the power of 32. Why is only the setup time left in RAX?
