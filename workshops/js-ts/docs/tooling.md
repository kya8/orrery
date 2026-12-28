# Running and diagnosing lessons

[Course map](../README.md) ·
[JavaScript and TypeScript for C++ programmers](js-for-cpp.md)

Start each section at the repository root. On Windows, use the PowerShell
launcher `.\orrery.ps1`. Where a block shows both Node and Bun,
use the line for the runtime you have. The two runtimes share one
installation of TypeScript.

## Confirm the tools Orrery will use

The [setup steps](../README.md#install-typescript) install the compiler
under `runners/node`. Check the runtime on your path and the local
compiler separately. For Node.js 24 or later, run

```sh
node --version
node runners/node/node_modules/typescript/lib/tsc.js --version
```

For Bun 1.5 or later, run

```sh
bun --version
bun --no-install ./runners/node/node_modules/typescript/lib/tsc.js --version
```

If the first command works and the second cannot find the file, repeat
the install step from the repository root. A global `tsc` can point to
a different compiler. The [workshop runner](../../../runners/node/run.mjs)
uses this project's copy.

Orrery tries Node first, then Bun. Check `ORRERY_RUNNER` if you see an
unexpected selection. To compare the same demo on two installations,
choose the runtime explicitly for each invocation.

```sh
./orrery js-ts -r node demo pulses
./orrery js-ts -r bun demo pulses
```

Both should report eight events. The guide star reading comes between
the first and second pulses. The demo waits for the next event loop turn
before printing the report. Compare the sequence of events.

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

The runner passes every top-level `.mts` file in the lesson to the
compiler. `--strict` enables strict type checks. `--noEmit` leaves no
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

## Separate a script name from its command

In [lesson 10](../exercises/10-tooling/lesson.md), look up each script
in [package.json](../exercises/10-tooling/package.json). A successful
exit alone tells you very little. Look for the names of both observation
tests in the output. If you see only the preview and two target names,
follow the file named in the script.

When both tools are available, compare `bun run test` with `bun test`
inside that lesson's directory. The first looks up a package script
that can invoke Node. The second starts Bun's test discovery. Use
`./orrery js-ts check 10` from the root to verify the wiring as well
as the utility it exercises.
