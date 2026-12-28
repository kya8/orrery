## 12 · Hints

1. The loop already visits each byte exactly once. The only conditional
   work is increasing the hot pixel count.
2. Read the low 32 bits of the threshold as `w2`. Now both operands of
   the comparison have the same width.
3. Use `cmp w4, w2` and `b.lo .Lnext` just before the increment.
   `b.ls` would skip an equal pixel too.
