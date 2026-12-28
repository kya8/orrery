## 06 · Hints

1. Ask when the counter should start over. Put its initialization in the
   function called once per new log.
2. Declare a `let` binding inside `make_log`, before it returns the
   arrow function. Update that binding inside the arrow function.
3. If the counter starts at zero, `++serial` advances it before returning
   its value. Use that value for the entry's `serial` field.
