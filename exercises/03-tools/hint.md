## 03 · Hints

1. Look at the `[unqualified]` diagnostics. The problem is the lookup on
   the right-hand side of each `text` binding.
2. The root object has `id: consoleWindow`. Its click handler already
   demonstrates the right way to name the owner.
3. Use `consoleWindow.station` and `consoleWindow.online`. Keep the
   conditional expression and both of its strings.
