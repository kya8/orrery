# 05 · Hints

1. Change the expression after `duration:`. Both values are already accessible
   on the root. You won't need an event handler.
2. In the nested rectangle, refer to root properties through `plan`. The fill's
   `parent.width` is the available distance in pixels.
3. `Math.min(1, fraction)` limits a nonnegative fraction to 1. Apply the limit
   before converting to pixels.
