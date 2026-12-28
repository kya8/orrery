## 05 · Hints

1. The two controls are already stored in `frames` and `seconds`. The
   browser sends an event to the control that changed.
2. Both listeners can use the same `refresh` function. It reads both
   current values on every call.
3. Use `frames.addEventListener("input", refresh)` and register the
   same callback on `seconds`. Leave the initial `refresh()` in place.
