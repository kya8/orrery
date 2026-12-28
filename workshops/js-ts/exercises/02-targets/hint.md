## 02 · Hints

1. Check `target.altitude` in a `filter` callback. Include the boundary.
2. Chain a `map` onto the filtered array so each selected object gets a
   fresh copy. A spread of the array alone copies references.
3. In an arrow function, parentheses around `({ ...target })` tell the
   parser that the braces describe an object to return.
