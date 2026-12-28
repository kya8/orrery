# 07 · Describe the required fields

Run `./orrery js-ts run 07`, then try
`./orrery js-ts check 07`. A handwritten note prints perfectly
but fails type checking. Which field is the compiler asking for?

## Check the shape

TypeScript uses **structural typing**. A value can satisfy a type just
by having the required properties with compatible types. Two records
need no common base class. Think of a C++ concept requiring specific
expressions to be valid.

```ts
type Named = { name: string };
function announce(item: Named): string {
    return "Next up " + item.name;
}

const guest = { name: "Ada", seat: 8 };
announce(guest);
```

The extra `seat` is fine on an existing value. Writing the object literal
directly in the call can trigger a separate excess property check, useful
for catching typos. Neither operation changes the object at runtime.

## Your edit

In `label.mts`, narrow the list of fields required by `Pointing`. A name
and a numeric altitude are both essential. The label should work with a
handwritten note or a richer catalog record. Keep the formatting intact.

Run `./orrery js-ts check 07` and inspect `types.mts`.
Each `@ts-expect-error` marks a call the compiler should reject. If a
directive becomes unused, you've admitted an invalid call. Try making
`altitude` optional to see which call slips through.

Run `./orrery js-ts docs tooling` for a walkthrough of the compiler's
first diagnostic and the difference between type checks and runtime tests.
