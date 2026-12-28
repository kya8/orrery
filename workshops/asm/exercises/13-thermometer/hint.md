## 13 · Hints

1. Keep the subtraction. Rounding the bias and the reading separately
   can lose a whole degree.
2. Dividing eighths by eight takes three right shifts. Try shifting
   −1 on paper. Every high bit should stay set.
3. Use `srai` with destination `a0`, source `t0` and immediate `3`.
   Leave the return address in `ra` alone.
