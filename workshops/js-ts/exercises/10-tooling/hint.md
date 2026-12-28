## 10 · Hints

1. Compare the values under `scripts`. A preview can finish successfully
   without running any assertions. Look for the file that imports `node:test`.
2. The name `test:bun` has no effect on the executable. Its command must
   start with `bun test`. Use `node --test` in the other command.
3. Use `node --test observation.test.mjs` and
   `bun test ./observation.test.mjs`. Keep the commands as JSON strings.
