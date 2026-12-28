# 01 · Measure an exposure

Run `./orrery js-ts run 01`. Three frames at 20 seconds
look right. Why does every other plan take exactly a minute too?

## Follow a value through a module

`run.mjs` imports a named function from `budget.mjs`. Each file is a
module with its own scope. An `export` makes a name available to import.
The leading `./` in the import path means “next to this module”.

Think of returning a small struct in C++. In JavaScript you can make the
object right where you return it.

```js
export function stack(boxes, pieces_per_box) {
    const count = boxes * pieces_per_box;
    return { count, dozens: count / 12 };
}

const { count, dozens } = stack(2, 9);
```

`{ count }` is short for `{ count: count }`. The last line picks named
properties out of the result. Both values are JavaScript numbers. Even with
integer inputs, division gives `1.5` dozen here.

## Your edit

In `budget.mjs`, replace the fixed example with a calculation. Both inputs
are positive whole numbers.

1. Return the total exposure time in seconds as `duration`.
2. Return the fraction of the 240-second budget used as `fill`. A full
   meter reads 1. The clock keeps counting after the meter fills up.

Run `./orrery js-ts check 01`. Predict what the clock and meter
will show for eight frames at 30 seconds and then for nine. Run it again
to check your prediction.
