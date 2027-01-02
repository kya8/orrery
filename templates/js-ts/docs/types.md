# Trace a TypeScript mismatch

A type annotation describes the input a function expects. It leaves
the runtime value unchanged. Save this example as `offset.mts`.

```ts
function adjust(value: number) {
    return value + 1;
}

console.log(adjust("4"));
```

Predict the output. Run `node offset.mts` or `bun run offset.mts`.
The quotes make the value a string, so `+` joins the two values into
`"41"`. Running the file alone can let this mistake through.

In a TypeScript editor, inspect the diagnostic at `"4"`. Follow the
argument back to the parameter declared as `number`. Replace the
string with the number `4` and run again. Why does the result become
`5` even though the body of `adjust` stayed the same?
