# 11 · Run the night shift

Run `./orrery js-ts run 11`. The same queue gets three different
time slots. Predict the first frame that won't fit into 99 seconds.
How much useful observing time would one extra second buy?

## Give the scheduler a camera

The browser demo can go over budget. Tonight the next team needs the
telescope on time. Finish as many whole frames as possible, in order.

The scheduler receives an async function. The demo supplies a camera that
prints, and the checks supply one that records when the shutter closes.
That lets you exercise the same schedule without waiting through real
exposures. A function type describes what every camera must agree on.

```ts
type Write = (message: string) => Promise<void>;

async function log_start(write: Write) {
    await write("Session started");
}
```

If the promise rejects, `await` throws. Without a handler the async
function's own promise rejects, giving its caller the same failure.

## Your edit

Implement `shift` in `shift.mts`. Each job has a positive whole frame
count and duration per frame. The budget is nonnegative. All times are
in seconds. Preserve the input and use the supplied report types.

1. Work through the jobs in order. Await each call to `expose` before
   starting the next frame. Let a camera failure stop the shift.
2. Before each exposure, check whether it fits. An exact fit counts.
   If it would overrun, return a paused report with elapsed time and
   the name of that target. Leave later jobs alone.
3. Return a done report when the queue is exhausted, even if it started
   empty. Count only completed exposures in elapsed time.

Run `./orrery js-ts check 11`. Compare the example with
`./orrery js-ts demo night-shift`. Which state would you need
to save to resume a partly completed job?
