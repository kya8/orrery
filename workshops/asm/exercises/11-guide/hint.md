## 11 · Hints

1. Keep the starting position in motor steps. Only the ticks need
   scaling.
2. Each left shift by one doubles the value. How many shifts take
   one tick to four steps?
3. Keep the three `x` registers in the starter's `add`. Append
   `, lsl #2` to shift the last input as part of the addition.
