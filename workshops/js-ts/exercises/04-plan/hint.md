## 04 · Hints

1. Rule out non-objects and `null` first. Then use `"frames" in input`
   and the same check for `seconds`. Each field still has type `unknown`.
2. A field needs three checks. Use `typeof` to narrow it to a number,
   `Number.isSafeInteger` for exact whole values and `> 0` for the range.
3. A helper with the return type `value is number` tells TypeScript what
   is true when the helper succeeds. Use it for both fields, then return a
   new object containing only `frames` and `seconds`.
