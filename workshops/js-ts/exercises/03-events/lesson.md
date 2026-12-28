# 03 · Wait for the shutter

Run `./orrery js-ts run 03`. The telescope has one camera.
Watch for a second shutter opening before the first closes. When does
the console announce that the session is over?

## Who waits for whom?

Calling an `async` function starts its body immediately and returns a
promise. At `await`, the function suspends. Its caller can carry on and
the event loop can handle other work. Once the promise settles, the
suspended function can resume. No extra thread is required.

```js
async function calibrate() {
    await cool_sensor();
    await take_dark_frame();
}
```

The second call starts only after the first succeeds. The caller can
`await calibrate()` to wait for both. Think about which function owns
each suspension point, as you would with a C++ coroutine.

Now inspect `events.mjs`. Each callback waits for its own exposure.
`forEach` ignores callback return values, including their promises.
It can finish visiting the whole list before any exposure completes.

## Your edit

Change `capture` in `events.mjs` so it calls `expose` once per target,
in order. Wait for each exposure to finish before opening the shutter
again. The returned promise should resolve only after the last exposure.
An empty session needs no camera calls.

Run `./orrery js-ts check 03`. In the demo, `next_turn()`
stands in for the camera. Why can the same function work for both this
stand-in and a real asynchronous camera?
