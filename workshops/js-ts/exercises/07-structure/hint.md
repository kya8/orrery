## 07 · Hints

1. Read the body of `label`. Which properties does it actually access?
2. The catalog can keep extra fields even when `Pointing` omits them.
   A question mark makes a field optional for every caller.
3. Remove `magnitude` from the type. Keep `name: string` and
   `altitude: number` required.
