## 01 · Hints

1. The two parameters supply everything you need to calculate the time.
   Give their product a local name with `const`.
2. Divide the total by `budget`. A 60-second exposure uses a quarter of
   the budget, so the result should be 0.25.
3. `Math.min(1, fraction)` puts a ceiling on the meter. Use the original
   total for the clock.
