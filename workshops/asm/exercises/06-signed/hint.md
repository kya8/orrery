## 06 · Hints

1. Once RAX holds the east reading, only a colder west reading should
   cause a second copy.
2. Use `cmp rdi, rsi`. A signed less-than-or-equal jump can skip the
   copy when the east probe is already the colder one or the two agree.
3. Insert `jle .done` after the comparison, then `mov rax, rsi`. Put
   `.done:` just above `ret` so both paths return the chosen reading.
