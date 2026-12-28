## 01 · Hints

1. The ID changes from call to call. A number written into the instruction
   would give the same answer every time.
2. Leave the destination as RAX because the caller looks there after `ret`.
3. Replace the constant with the first argument register. In Intel syntax
   the copy is `mov rax, rdi`.
