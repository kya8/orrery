## 03 · Hints

1. `await` in the callback suspends the callback. Move the wait into
   `capture` itself so its caller sees the pending work.
2. `Promise.all` could wait for all exposures to end, but calling
   `expose` for every target up front would still overlap them.
3. A `for (const target of targets)` loop can suspend between iterations.
   Put `await expose(target)` in its body.
