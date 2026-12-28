# 15 · Fit a night into the queue

Run `./orrery asm run 15`. The first plan fits exactly. The next one
starts with a cancelled exposure. Can the camera really use thousands
of seconds in a 100-second window?

## Read a packed plan

Each block consumes two consecutive bytes. In the first byte, bit 7
marks a disabled block. Bits 0–6 hold its frame count. The second byte
holds the unsigned exposure time in seconds per frame.

For example, `[0x82, 10, 3, 8]` describes two blocks. Skip the first
because its high bit is set. The second takes 24 seconds. Once you rule
out disabled blocks, the whole first byte is a valid frame count.

The starter uses `xor eax, eax` to clear the total and `test rsi, rsi`
to check for an empty plan. Like a bitwise AND, `test` sets the zero
flag if no selected bits are set. It leaves both operands unchanged.

```asm
test cl, 0x04
jnz .Lpriority
```

This branches when bit 2 is set. What mask would select bit 7?

`jz` and `jnz` are alternate names for `je` and `jne`. The second
load uses `r8d`, the low 32 bits of `r8`. Like a write to `eax`,
writing `r8d` clears the high half of the full register.

## Your edit

Complete the loop in `x86_64.s`. RDI points at the plan, RSI counts
blocks and RDX is the remaining unsigned 64-bit budget.

1. Advance past disabled blocks without spending time.
2. Charge each active block in full, including one that fits exactly.
3. Stop at the first active block you cannot afford. Return the total
   seconds spent in RAX. Never inspect a block beyond the count.

Run `./orrery asm check 15`. With 100 seconds left and active blocks
of 60, 50 and 10 seconds, why is the answer 60 instead of 70?
