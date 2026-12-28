## 10 · Hints

1. Find the last write to `ecx` before the multiplication. Which
   function is allowed to change that register?
2. Save the incoming `rbx` before copying the frame count into it.
   Multiply while `rbx` still holds the count.
3. Replace `sub rsp, 8` with `push rbx` and `add rsp, 8` with
   `pop rbx`. Change both uses of `rcx` in `observe` to `rbx`.
   Leave the helper's scratch register alone.
