## 08 · Hints

1. Mark the uses of `number` that refer to an item. Only the score must
   stay numeric.
2. Declare `best<T>` and accept `readonly T[]`. The scorer receives one
   element from that array, so its type is `(item: T) => number`.
3. The result and `winner` both have type `T | undefined`. Keep the
   initial score below every finite number.
