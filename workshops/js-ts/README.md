# JavaScript and TypeScript

Operate a telescope from the console and the browser. The course assumes
you know C++ and starts with JavaScript modules. The examples share a
setting with the QML course. Every lesson stands on its own.

## Choose your tools

Set up the [shared launcher](../../README.md) first. Qt Core is needed
for the terminal app. This workshop uses neither Qt Quick nor a browser
server. Run the commands below from the repository root. Substitute
`.\orrery.ps1 js-ts` for `./orrery js-ts` in Windows PowerShell.
In a terminal, `./orrery` opens the picker unless `ORRERY_WORKSHOP` is set.
Naming `js-ts` on the command line overrides that setting.

With Node.js 24+ and npm, run

```sh
npm ci --prefix runners/node
./orrery js-ts
```

With Bun 1.5+, run

```sh
bun install --cwd runners/node --frozen-lockfile
./orrery js-ts -r bun
```

Choose either install command. Both lockfiles pin the same TypeScript
compiler. Orrery selects the first compatible runtime it finds, checking
Node.js first, then Bun. Set `ORRERY_RUNNER` to `node` or `bun` to choose
one for your shell. The `-r` and `--runner` options override that setting
for one invocation. The selected runtime runs examples, tests and the
compiler. Switching runtimes keeps your edits and progress.

If both runtimes are installed, compare the results of the same check.

```sh
./orrery js-ts -r node check 01
./orrery js-ts --runner bun check 01
```

Run `./orrery js-ts lessons` to see your progress. Open a lesson with
`./orrery js-ts 01` or its files with `./orrery js-ts edit 01`.
Edit the files listed under the lesson title. Your copies live in
`local/workshops/js-ts/exercises/`. The launcher checks on save. Press
**h** for hints and **o** for the full compiler or test output. The
browser examples print a local URL. Open it and reload after editing.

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
the strict compiler diagnostics. Add `--runner bun` before the command
to use Bun throughout.

```sh
./orrery js-ts run 07
./orrery js-ts lint 07
./orrery js-ts check 07
```

Both paths run `tsc --strict --noEmit` on the lesson's `.mts` files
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
