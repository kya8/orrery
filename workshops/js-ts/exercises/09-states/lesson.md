# 09 · Handle every station state

Run `./orrery js-ts run 09`. Which lines are still raw
objects? Run `./orrery js-ts check 09` and look for the same
cases in the compiler diagnostic.

## Let a tag choose the payload

A **discriminated union** gives each alternative a distinct literal
value in a common field. Think of a C++ `std::variant` with a readable
tag. Checking that tag tells TypeScript which fields are available.

```ts
type Door = { kind: "closed" } | { kind: "open"; angle: number };

function angle(door: Door): number {
    if (door.kind === "open") return door.angle;
    return 0;
}
```

A closed door carries no angle. In `state.mts` the same idea applies
to station states. Each returning branch removes one alternative from
the code that follows it. When none remain, the type is `never`.
Assigning to a `never` variable gives the compiler a way to flag a
missing case, including any state added later.

## Your edit

Complete the switch in `describe` in `state.mts`. Keep the union and
the final `never` check intact. A tracking state should read
`Tracking Deneb` for Deneb. A fault should read `Fault 27` for code 27.
Zero is also a valid fault code, even though JavaScript treats it as
false in a condition.

Run `./orrery js-ts check 09` again. For an experiment, add
`{ kind: "parked" }` to the union. Where does the compiler ask you to
handle the new state? Undo the experiment when you're done.
