# JavaScript and TypeScript

Operate a telescope from the console and the browser. The course assumes
you know C++ and starts with JavaScript modules. The examples share a
setting with the QML course. Every lesson stands on its own.

Read [JavaScript and TypeScript for C++ programmers](docs/js-for-cpp.md)
or [Running and diagnosing lessons](docs/tooling.md). Press **i** in
the workshop or run `./orrery js-ts docs` to browse both guides.

## Install TypeScript

After [setting up Orrery](../../README.md#start-learning), install the
compiler once with either [supported runtime](../../README.md#choose-a-runner).
Both lockfiles pin the same version.

| Tools | Install command |
|---|---|
| Node.js and npm | `npm ci --prefix runners/node` |
| Bun | `bun install --cwd runners/node --frozen-lockfile` |

Browser examples print a local file URL. Open it in your browser and
reload after each edit. You don't need a web server or Qt Quick.

## Course map

1. [Measure an exposure](exercises/01-budget/lesson.md) with a module.
2. [Copy a target list](exercises/02-targets/lesson.md) without aliasing.
3. [Wait for the shutter](exercises/03-events/lesson.md) with promises.
4. [Read an unknown plan](exercises/04-plan/lesson.md) from a camera.
5. [Wire a live meter](exercises/05-view/lesson.md) in the browser.
6. [Keep independent logs](exercises/06-closures/lesson.md) with closures.
7. [Describe required fields](exercises/07-structure/lesson.md) in TS.
8. [Pick the best candidate](exercises/08-generics/lesson.md) generically.
9. [Handle every state](exercises/09-states/lesson.md) with a tagged union.
10. [Run scripts with Node and Bun](exercises/10-tooling/lesson.md).
11. [Run the night shift](exercises/11-capstone/lesson.md) on a deadline.
12. [Predict the camera log](exercises/event-order/lesson.md) before running.

Try [Night shift](demos/night-shift/README.md) before the first lesson
and [Pulses](demos/pulses/README.md) after the third.

```sh
./orrery js-ts demo night-shift
./orrery js-ts --runner bun demo pulses
```

## Try the same work with different tools

### Scripts, tests and watch mode

In [lesson 10](exercises/10-tooling/lesson.md), a successful script
initially runs the wrong file. Check what each script actually executes.
Once you've opened that lesson, run the following in a second terminal.
Choose the column of commands for your runtime.

```sh
cd local/workshops/js-ts/exercises/10-tooling
```

| Task | Node and npm | Bun |
|---|---|---|
| Named preview | `npm run observe` | `bun run observe:bun` |
| Named tests | `npm test` | `bun run test:bun` |
| Discover tests | `node --test` | `bun test` |
| Rerun on edits | `node --watch run.mjs` | `bun --watch run.mjs` |

Try changing a number in `run.mjs`. Stop watch mode with Ctrl+C.
These direct commands leave progress alone. The launcher records a pass
after its own checks succeed. Read the [Bun runtime guide][run] and
[test runner guide][test] for more options.

### Type checking and linting

From the repository root, try the starter for lesson 07. It runs, yet its
declared parameter type rejects one valid caller. Compare the result with
the strict compiler diagnostics.

```sh
./orrery js-ts run 07
./orrery js-ts lint 07
./orrery js-ts check 07
```

Node.js and Bun run `tsc --strict --noEmit` on the lesson's `.mts` files
during lint and check. For JavaScript, lint uses Node syntax checks or
`bun lint`. The tests exercise runtime behavior separately. The compiler
comes from the [locked runner package][pkg]. After installation the
launcher never needs to fetch tools on demand.

### Bundle a shift with Bun

From the root, prepare the reference capstone and build its entry point
with the [Bun bundler][build]. This example uses the Node target so you
can compare the same generated JavaScript with both runtimes.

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

[run]: https://bun.sh/docs/runtime
[test]: https://bun.sh/docs/test
[pkg]: ../../runners/node/package.json
[build]: https://bun.sh/docs/bundler
