# 04 · Read an unknown plan

Run `./orrery js-ts run 04`. The station receives JSON from
several cameras. One sends `"20"` as text instead of the number `20`.
Can a TypeScript type annotation catch this after the data arrives?

## From unknown to usable

The `.mts` extension marks a TypeScript module. Node strips type syntax
before running this file. The workshop also runs the TypeScript compiler
when checking your work. A type assertion like `input as Plan` is erased
at runtime, so it can't validate input from a camera.

Treat incoming data as `unknown`. TypeScript tracks the checks along each
control path and narrows the set of possible values.

```ts
function station_name(input: unknown): string | undefined {
    if (typeof input !== "object" || input === null || !("name" in input)) {
        return undefined;
    }
    return typeof input.name === "string" ? input.name : undefined;
}
```

Even `null` has `typeof` equal to `"object"`. The guard rules that out
before checking the property. Think of `Plan | undefined` as filling a
similar role to `std::optional<Plan>` at the call site.

## Your edit

Implement `read_plan` in `plan.mts`. Accept an object only when both
`frames` and `seconds` are positive safe integers. Return just those two
fields, dropping any extra camera metadata. Return `undefined` for every
invalid input, including numeric strings. Use runtime checks so TypeScript
can infer the types without a cast.

Run `./orrery js-ts check 04`. Try replacing your checks with
`return input as Plan` for one run. Which part of the check catches it?
