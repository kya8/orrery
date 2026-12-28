# Package and process contract

Create `workshops/<slug>/workshop.json`. Use lowercase letters, digits and
hyphens for slugs. Avoid command names and all-numeric slugs. Orrery
discovers packages by directory name. Include the slug in examples like
`./orrery night-log check 01` so they work in any shell.

```json
{
  "title": "Night log",
  "requires": ["Node.js 24+ or Bun 1.5+"],
  "runners": [
    {
      "name": "node",
      "command": ["node", "runners/node/run.mjs"],
      "minimum_version": "24.0"
    },
    {
      "name": "bun",
      "command": ["bun", "--no-install", "run", "runners/node/run.mjs"],
      "minimum_version": "1.5"
    }
  ],
  "lessons": [
    {
      "name": "01-count",
      "chapter": "I   Observations",
      "files": ["count.mjs"],
      "console": true,
      "failure": "Count every frame.",
      "wrong_failure": "Count duplicate targets twice."
    }
  ]
}
```

- Number lessons consecutively from 01. The directory under `exercises/`
  matches `name`. Optional `chapter` starts a section. Optional `short_title`
  fits a narrow sidebar. Set `console` to show output when a run exits.
  Set `lint` to false if unsupported.
- Start `lesson.md` with `# 01 · Count frames` and the task with
  `## Your edit`. Supply `hint.md`. Other flat files form the starter.
  List editable files in `files` and provide exactly those in `solution/`.
  To test a misconception, override a subset of the solution in `wrong/`.
  Set `failure` and, if applicable, `wrong_failure` to distinctive substrings
  of actual failing diagnostics. Keep learner code out of validation paths.
- Optional `demos` is an array of objects with `name`, `title` and `key`.
  Use a free lowercase shortcut such as `m` or `b` and a matching directory
  under `demos/`. Leave `i` available for Docs.
- The Node runner uses `check.mjs` (node:test) and `run.mjs` or a standalone
  `index.html`. Use native modules and erasable TypeScript in `.mts` files.
  Run `npm ci --prefix runners/node` or
  `bun install --cwd runners/node --frozen-lockfile` for the compiler.
- List runners in priority order with unique names and argument arrays.
  Orrery uses the first executable it finds that satisfies its optional
  `minimum_version`. This check runs the executable with `--version` and
  expects a numeric version such as `v24.0.1` or `1.5.0`.
  Use `-r NAME` to test a runner explicitly. Runners share learner files
  and progress. For a Node-only course omit Bun and adjust `requires`.
- For Qt, follow the QML package's `kind` values and CMake target conventions.
  Qt builds need each course's lesson targets to follow the `lesson_NN`
  naming convention. The supplied preview loads `Main.qml`.

## Companion guides

Orrery discovers `docs/<name>.md` directly inside a workshop in filename
order. Use lowercase letters, numbers and single hyphens for names.
Start the file with `# Title` and include a nonempty body. No manifest
entry or runner is required to read a guide. Other assets such as PNGs
can share the directory. Keep every Markdown line below 80 characters.

Use `##` sections, short lists, fenced examples and relative Markdown
links. Use `./orrery <slug> docs <name>` in lesson text to point to a
guide. For example, `./orrery qml docs qt-for-cpp` reads
`workshops/qml/docs/qt-for-cpp.md`. Avoid depending on a browser,
external links or a completed exercise for the explanation.

## Adding a runner

The launcher executes the runner argument array directly from the repository
root, appending five arguments in order.

1. Action (`check`, `run`, `lint`, `demo` or `check-demo`).
2. Workshop root relative to the repository.
3. Lesson or demo name.
4. Staged lesson directory or tracked demo directory.
5. Variant (`work`, `solution`, `starter` or `wrong`).

Use the supplied directory. Return zero on success, print actionable errors
on failure and make checks noninteractive. A demo check must finish without
opening a UI. Runner code, exercises and manifests are executable project
inputs. Review unfamiliar code before running it.
