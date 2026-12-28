## 05 · Hints

1. Write the comparison in C++ first. Which single condition would make
   the scheduler reject the exposure?
2. After `cmp rdi, rsi`, jump to a rejection label only if the first
   value is strictly above the second. Equality should still succeed.
3. Use `ja .over`. Let the next two instructions be `mov eax, 1` and
   `ret`. Put `.over:` above the original zero and return path.
