# 08 · Pick the best candidate

Run `./orrery js-ts run 08`. One scoring rule picks the
highest target. Another picks the brightest. Does the result need to
be a number just because the score is one?

## Keep the relationship between types

A type parameter gives a name to a type supplied by a caller. Compare
this generic function with a C++ function template.

```ts
function first<T>(items: readonly T[]): T | undefined {
    return items[0];
}

const name = first(["Vega", "Rigel"]);
```

TypeScript infers `string` for `T` here. The result can also be
`undefined` because an array may be empty. The type parameter disappears
at runtime. There's one JavaScript function for every kind of item.

Now consider a callback of type `(item: T) => number`. The caller gets
to read the fields of its own item type while the ranking algorithm only
needs a numeric score.

## Your edit

In `best.mts`, make `best` generic over the type of item. Preserve the
read-only input, the callback's numeric result and the possibility of an
empty list. Update the local winner's type too. Assume all scores are finite.
Keep the first item with the highest score, even if all are negative.

Run `./orrery js-ts check 08`. Follow the inferred types in
`types.mts`. Why can one caller read `altitude` from its winner while
another gets a string?
