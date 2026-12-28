# Pulses

Read [pulses.mjs](pulses.mjs) first. Does the guide star reading arrive
before, between or after the two pulses? Run this from the repository root.

```sh
./orrery js-ts demo pulses
```

You can also run `node run.mjs` in this directory with Node 24.

Like a C++ coroutine with an eager start, `expose` enters its body on the
caller's stack. Even an already fulfilled promise makes `await` suspend.
The first resumption joins the microtask queue before the guide star
reading. The second joins it when the first pulse runs.

Why does `then` run so late despite appearing early? Registering a handler
on a pending promise saves it until the promise settles. Both pulses have
to finish first. The report waits for a separate event loop turn.

Move `queueMicrotask` above the call to `expose`. Predict the new order,
run it again and compare. Did any synchronous line move?
