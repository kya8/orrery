# 12 · Hints

1. Check the divisor before using integer division. The budget can vary in
   the checks, even though the UI always supplies 300.
2. Place the same Qt annotation as on `frames_for` before the return type of
   `label`. In the binding, call the method on `planner` with `root.targetName`
   and `root.frames`. Use the returned string directly.
