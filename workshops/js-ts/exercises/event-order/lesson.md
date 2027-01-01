# Predict the camera log

The camera team wants to know when it can report a frame. Imagine the
camera finishes instantly. Does waiting for it still change the log?

An async function runs until it reaches an `await`. Even when the promise
has already resolved, the rest of that function resumes in a later
microtask. The caller can continue immediately.

```js
async function expose() {
    log.push("open");
    await Promise.resolve();
    log.push("close");
}

const frame = expose();
if (wait)
    await frame;
log.push("reported");
await frame;
```

## Task

1. Write down the three log entries in order for `wait = false`.
2. Predict the order for `wait = true`. Which function pauses first?
3. Press **r** or run `./orrery js-ts run event-order`. Compare the logs
   with your predictions. Explain why the final wait cannot change an
   entry that the caller has already made.

When you can explain both traces, press **Enter** or run
`./orrery js-ts complete event-order`. There is no code to edit.
