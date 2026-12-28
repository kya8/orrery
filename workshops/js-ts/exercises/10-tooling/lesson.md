# 10 · Run scripts with Node and Bun

Run `./orrery js-ts run 10`. The TypeScript utility prints
the right exposure times. Does a successful test script prove that
either of the tests in `observation.test.mjs` ran?

## Follow a command

In a second terminal, enter the exercise from the repository root.
Try the pair for your installed tools, or compare both pairs.

```sh
cd local/workshops/js-ts/exercises/10-tooling
npm run observe
npm run test
bun run observe:bun
bun run test:bun
```

A package manager can install dependencies and run named scripts.
A runtime executes the program. Here npm looks up `observe` in the
`scripts` object in `package.json`. The command it finds, `node run.mjs`,
starts Node.js. The runtime loads the imported `.mts` file. There's
nothing to install in this package.

Bun can fill both roles. The colon in `observe:bun` is just part of
the key. Try `bun run observe` if you also have Node. Which runtime
does the log report? Now compare `bun run test`, which selects the
package script, with `bun test`, which discovers test files directly.

## Your edit

Keep both preview scripts in `package.json`. Replace the two test
commands so each runs only `observation.test.mjs` with its own runner.
Use `node --test` for `test` and `bun test` for `test:bun`. Give each
command the test filename directly.

Repeat `npm run test` or `bun run test:bun`. Look for two passing tests,
including one about leftover seconds. From the repository root, run
`./orrery js-ts check 10`. It checks both command lines and
runs the tests with the active runtime.
