# Running and diagnosing lessons

[Course map](../README.md#course-map) ·
[JavaScript and TypeScript for C++ programmers](js-for-cpp.md)

Run commands from the repository root unless a section changes
directory. Where two runtimes appear, use the one you have.

## Confirm the tools Orrery will use

Run `./orrery js-ts doctor` to see the selected runtime, executable paths
and TypeScript version. If a runtime is missing, check your `PATH`.
If the compiler is missing or has the wrong version, repeat the
[install step](../README.md#install-typescript). Orrery uses the copy
under `runners/node`, even if a global `tsc` works.

Check `ORRERY_RUNNER` if the selection surprises you. When both runtimes
are available, compare the [Pulses demo](../demos/pulses/README.md).

```sh
./orrery js-ts -r node demo pulses
./orrery js-ts -r bun demo pulses
```

Both should report eight events. Where does the guide star reading
appear relative to the first and second pulses?

## Locate the file under test

Run `./orrery js-ts --plain show 03` to see the files for
[the shutter exercise](../exercises/03-events/lesson.md). Open them
with `./orrery js-ts edit 03`. Three directories serve different jobs.

- `workshops/js-ts/exercises/03-events/` contains the published starter.
- `local/workshops/js-ts/exercises/03-events/` is your working copy.
  When a change seems invisible, check your editor's full path first.
- `build/workshops/js-ts/` holds isolated copies for reference checks
  and validation. Changes there can disappear on the next check.

Use `./orrery js-ts run 03` to see console output from `run.mjs`.
Use `./orrery js-ts check 03` to run `check.mjs` and record a pass.
The example prints activity. The test records the order of events and
compares it with the behavior the camera requires.

## Isolate a failing test

In a second terminal, enter the working copy you just prepared.

```sh
cd local/workshops/js-ts/exercises/03-events
```

Run the test file directly to inspect the native failure report.
These commands leave Orrery's progress record alone.

```sh
node --test --test-reporter=spec check.mjs
bun --no-install test ./check.mjs
```

In the starter, one test fails while the empty session already works.
Read the first assertion message, then follow its file and line number
into [check.mjs](../exercises/03-events/check.mjs). The simulated shutter
logs its opening immediately and its closing on a later turn. Is the
log too short, or does it contain enough entries in the wrong order?
Those symptoms point to different mistakes.

To inspect just the passing case, select its name.

```sh
node --test --test-name-pattern="empty session" check.mjs
bun --no-install test ./check.mjs -t "empty session"
```

Replace `empty session` with `one camera` to concentrate on the failing
case. After editing, run the full check from the repository root.

## Read a TypeScript diagnostic

In [lesson 07](../exercises/07-structure/lesson.md), the program prints
two labels. The compiler still rejects a call in the starter. To
reproduce the discrepancy without touching a learner copy, run the
published example directly.

```sh
node workshops/js-ts/exercises/07-structure/run.mjs
bun --no-install run ./workshops/js-ts/exercises/07-structure/run.mjs
```

Now examine your own copy with `./orrery js-ts lint 07`. If you've
already finished the lesson, use `./orrery js-ts validate 07` to check
that the original starter still fails as intended.

The starter diagnostic begins in `types.mts` with error `TS2345`.

1. Find the call in [types.mts](../exercises/07-structure/types.mts).
   The reported line and column point to an argument.
2. Compare that value with the parameter type in
   [label.mts](../exercises/07-structure/label.mts). Which properties can
   the caller supply? Which ones does the function read?
3. Read the calls marked `@ts-expect-error`. An unused directive means a
   call intended to be invalid now compiles. Check the public type before
   changing the function body.

The runner checks `.mts` files throughout the exercise, including nested
sources. It skips hidden entries, `node_modules`, `build` and `dist`.
`--strict` enables strict type checks. `--noEmit` leaves no
generated JavaScript behind. `--erasableSyntaxOnly` keeps the examples
compatible with removing type annotations before execution.

A type error stops `check` before the runtime tests start. On a clean
type check, `check` runs the tests. For `lint`, Node uses `--check` on
JavaScript files and Bun runs `bun lint` on JavaScript and TypeScript.
Thus a lint result can differ between runtimes even with the same
compiler installed.

## Inspect a browser event

Run `./orrery js-ts run 05` and open the printed file URL. In the
browser's developer tools, open the console. Move the frame slider,
then inspect these expressions one at a time.

```js
document.getElementById("frames").value
document.getElementById("frames").valueAsNumber
document.getElementById("clock").textContent
```

The first two expressions read the same control as text and as a number.
The third reads the displayed total. If the input changes but the total
doesn't, set a breakpoint inside `refresh` in
[view.js](../exercises/05-view/view.js). Reload the page and continue
past the initial draw. Does moving the slider stop there again?

The [automated check](../exercises/05-view/check.mjs) sends input events
to simulated controls. It can check the readings without a browser.
Use the page itself to check the layout, keyboard interaction and focus.
Reload after saving changes to the script.

## Compare package scripts and test discovery

Run `./orrery js-ts --plain show tooling` to prepare
[lesson 10](../exercises/10-tooling/lesson.md). In a second terminal,
enter your copy and inspect the scripts in
[package.json](../exercises/10-tooling/package.json).

```sh
cd local/workshops/js-ts/exercises/10-tooling
```

Try the commands for your runtime. The first previews the program,
the second runs a named test script and the third discovers tests.

```sh
npm run observe
npm test
node --test
```

```sh
bun run observe:bun
bun run test:bun
bun test
```

Look for both observation test names. If a successful script prints
only two targets, which file did it run? With both runtimes available,
compare `bun run test` with `bun test`. The package script can invoke
Node.js even when Bun starts it.

Try `node --watch run.mjs` or `bun --watch run.mjs`. Change a number in
`run.mjs` and stop the watcher with Ctrl+C. These commands leave progress
alone. Run `./orrery js-ts check tooling` from the root to check the
wiring and the utility. See Bun's [runtime](https://bun.sh/docs/runtime)
and [test runner](https://bun.sh/docs/test) guides for more options.

## Bundle a shift with Bun

From the root, prepare the reference capstone and build its entry point
with the [Bun bundler](https://bun.sh/docs/bundler). Use the Node target
to compare the same generated JavaScript with both runtimes.

```sh
./orrery js-ts --runner bun verify 11
cd build/workshops/js-ts
bun build solutions/answers/11-capstone/run.mjs --target node --outfile log.mjs
bun log.mjs
node log.mjs
```

If you have only Bun, skip the last command. Inspect `log.mjs`.
Where did the import of `shift.mts` go? Compare the output at 99 and
100 seconds with the unbundled program. Type checking was a separate
step during verification.
