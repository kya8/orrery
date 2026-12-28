## 08 · Hints

1. Follow the instruction after `add`. The starter falls through to `ret`.
2. A pixel occupies one byte. Advance the index in `rcx` by one each time.
3. Put `inc rcx` and `jmp .Lnext` after the addition. Keep the full sum
   in `rax` even though the load reads just one byte.
