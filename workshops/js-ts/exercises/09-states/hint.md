## 09 · Hints

1. Each missing `kind` needs its own returning branch. Keep the compiler
   watching for future alternatives by leaving out a catch-all branch.
2. In the `"tracking"` case use `state.target`. In the `"fault"` case
   use `state.code`. These fields are required in their own variants.
3. Concatenating `"Fault " + state.code` will preserve zero. The
   expression `state.code || "unknown"` would discard it.
