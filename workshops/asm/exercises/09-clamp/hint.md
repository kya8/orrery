## 09 · Hints

1. The branch already skips values at or below the limit. Look at the
   destination of the instruction just before `inc rax`.
2. At that point `rdi` still points to the current pixel. The next trip
   will overwrite `cl` regardless of what you put there.
3. Store `dl` into `byte ptr [rdi]`. Keep the unsigned branch so a value
   like 255 compares above 100.
