## 14 · Hints

1. Try the forecast 99, 8, 12, 66 with a limit of 20. Checking only
   the disjoint pairs misses the clear window in the middle.
2. After the first sample passes, load the next byte with
   `lbu t2, 1(a0)`. Reuse the same rejection branch on the new value.
3. At `.Lnext`, change both increments to one. The pointer and the
   index must always describe the same minute. Keep the length guard.
