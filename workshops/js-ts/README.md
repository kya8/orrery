# JavaScript and TypeScript

Operate a telescope from the console and the browser. Start with
JavaScript modules, then use TypeScript to catch invalid calls and
schedule observations against a deadline.

[JavaScript and TypeScript for C++ programmers](docs/js-for-cpp.md) ·
[Running and diagnosing lessons](docs/tooling.md)

## Install TypeScript

After [setting up Orrery](../../README.md#start-learning), choose one
command from the repository root. Both runtimes share the same
[pinned compiler](../../runners/node/package.json).

| Tools | Install command |
|---|---|
| Node.js 24+ and npm | `npm ci --prefix runners/node` |
| Bun 1.5+ | `bun install --cwd runners/node --frozen-lockfile` |

```sh
./orrery js-ts doctor
./orrery js-ts
```

Browser examples print a local file URL. Open it and reload after each
edit. No web server is required.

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

## Demos and experiments

- Before lesson 01, try [Night shift](demos/night-shift/README.md)
  with **m**. Can the clock exceed the budget when the bar is full?
- After lesson 03, try [Pulses](demos/pulses/README.md) with **b**.
  Predict the order of the log, then compare Node.js and Bun.
- For lesson 10, compare [test discovery and watch mode][scripts].
  After the capstone, [bundle the shift with Bun][bundle].

[scripts]: docs/tooling.md#compare-package-scripts-and-test-discovery
[bundle]: docs/tooling.md#bundle-a-shift-with-bun
