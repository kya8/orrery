# Package and process contract

Create `workshops/<slug>/workshop.json` and `curriculum.md` in the same
directory. Follow the [version 1 schema][schema]. Use lowercase letters,
digits and single hyphens for slugs. Avoid all-numeric workshop names and
CLI command names. Run examples from the repository root and include the
workshop slug, as in `./orrery js-ts run budget`.

[schema]: ../../../../schema/workshop.schema.json

## Manifest

This example uses the Node runner for a short workshop called `night-log`.
The learner predicts the result of reading a log, then repairs a counter.

```json
{
  "$schema": "../../schema/workshop.schema.json",
  "schema_version": 1,
  "runner_protocol": 2,
  "title": "Night log",
  "audience": "Programmers learning JavaScript arrays.",
  "prerequisites": ["Read functions and simple loops."],
  "objectives": ["Count every observation, including repeated targets."],
  "requires": ["Node.js 24+"],
  "runners": [
    {
      "name": "node",
      "command": ["node", "runners/node/run.mjs"],
      "minimum_version": "24.0"
    }
  ],
  "lessons": [
    {
      "id": "read-log",
      "name": "log-preview",
      "activity": "predict",
      "objective": "Predict how many entries a repeated target creates.",
      "introduces": ["array-entries"],
      "completion": "confirm",
      "files": [],
      "shared": ["data/log.json"],
      "console": true
    },
    {
      "id": "count",
      "name": "counter",
      "activity": "repair",
      "objective": "Count entries in empty and nonempty logs.",
      "reinforces": ["array-entries"],
      "files": ["src/count.mjs"],
      "shared": ["data/log.json"],
      "console": true,
      "failure": "Return zero for an empty log.",
      "wrong_failure": "Count repeated targets separately.",
      "variants": [
        {"name": "loop"},
        {"name": "skip-last", "failure": "Include the last entry."}
      ]
    }
  ]
}
```

Use `prerequisites` for assumed knowledge, `requires` for tools and
`objectives` for course outcomes. Give each lesson its own `objective`.
An `activity` is an open-ended slug such as `predict`, `configure`,
`refactor` or `debug`. It describes the interaction. The `completion`
field controls how Orrery records a pass.

## Order and concepts

- `lessons` sets display order. Each unique `id` is a stable selector.
  Keep it across edits and moves. Avoid purely numeric IDs and `all`.
  Here `./orrery night-log show count` and `./orrery night-log show 02`
  select the same lesson. Use stable IDs in examples that should survive
  reordering.
- `name` selects a unique folder under `exercises/`. Existing learner
  copies also use this name. Keep it stable where possible. The Qt
  runner needs a unique two-digit prefix as in `01-kit`.
- Provide `introduces`, `reinforces` or both. Use nonempty lists of
  concept slugs. Each introduction is unique across the course. A lesson
  may reinforce only concepts introduced by earlier lessons.
- `chapter` begins a section. `short_title` fits a narrow sidebar.
  Set `console` to true for output that stays visible after the run.
  Set `lint` to false when the runner has no lint action for a lesson.

Begin `curriculum.md` with `# Title`. Put general design notes before
the first lesson. Give each ID exactly one `## <id>` heading followed
by teaching notes. Reserve level two for these IDs. The example above
needs `## read-log` and `## count`. See the [JS/TS plan][plan].

[plan]: ../../../../workshops/js-ts/curriculum.md

## Exercise files

Each `exercises/<name>/` contains a `lesson.md` starting with `# Title`
and a nonempty task under `## Task`. Existing `# 01 · Title` and
`## Your edit` headings also work. Supply `hint.md` with progressive
hints. Keep explanations and hints free of complete answers and direct
solution links.

Place the starter, runnable example, checks and support files beside
these documents. Nested paths are supported. Orrery stages these inputs
recursively, excluding the two documents and the root directories
`solution/`, `wrong/` and `variants/`. Use relative paths with forward
slashes, regular files and portable names. Avoid dotfiles, symlinks,
case collisions and names ending in a space or period.

Put common inputs in `shared/` at the workshop root and list just the
required paths per lesson in `shared`. Here `shared/data/log.json`
becomes `data/log.json` in each staged example. Shared paths cannot
collide with local files or serve as editable files.

After a package update, `check` flags outdated support files. Learners
can use `./orrery night-log refresh count` to back up and update those
files while preserving editable files. Author validation always stages
fresh copies independently of the learner workspace.

## Completion

- **check** is the default. List one or more editable starter paths in
  `files`. Supply exactly those paths under `solution/`. A lesson with
  `failure` must fail its starter check and emit that text. Omit the
  field when the starter already passes, for example when refactoring a
  loop. In that case a learner must change at least one editable file
  and pass the checks. Define what to preserve and how to judge the edit.
- **confirm** uses `"files": []` and a passing runnable example with a
  check. Omit `solution/`, `wrong/` and `variants/`. Leave out `failure`,
  `wrong_failure` and `variants`. Give learners a prediction or comparison
  to make. They run `./orrery night-log run read-log`, reflect and then
  use `./orrery night-log complete read-log` or **Enter** in the lesson.
  A passing example alone does not record initial completion.

## Variants

Each fixture overlays the reference solution. Mirror the editable paths
you override and change at least one file. All other editable files come
from `solution/`. Keep checks and inputs identical for every attempt.

- `wrong/` holds one rejected answer. Pair it with `wrong_failure`.
- Register each `variants/<name>/` in `variants` with a unique slug.
  Include `failure` for a rejected answer. Omit it for an accepted
  alternative. For instance, `variants/loop/src/count.mjs` must pass
  and `variants/skip-last/src/count.mjs` must fail in the sample above.

For every expected failure use a distinctive, stable substring of the
actual diagnostic. The runner must also exit unsuccessfully. Choose
messages that explain the observed mistake across all declared runners.
See [assembly lesson 05][budget] and its [manifest][asm]. One variant
reverses the operands and still branches correctly. Another computes
the right value but skips the conditional jump required by the task.

[budget]: ../../../../workshops/asm/exercises/05-budget/lesson.md
[asm]: ../../../../workshops/asm/workshop.json

## Companion guides

Orrery discovers `docs/<slug>.md` in filename order without a manifest
entry. Start with `# Title` and a nonempty body. Use `##` sections,
short lists, fenced examples and relative links. Keep Markdown lines
under 80 columns. Other assets such as PNGs can share the directory.

Link the guides from the workshop README. Mention **i** in the TUI and
`./orrery <slug> docs`. To open a specific guide use its filename stem,
as in `./orrery qml docs qt-for-cpp`. Keep shared launcher instructions
in the root README.

## Runners and demos

List runners in priority order with unique names and argument arrays.
Orrery uses the first available executable satisfying `minimum_version`,
when set. Its `--version` output must start with a numeric version such
as `v24.0.1` or `1.5.0`. Use `-r <name>` to select one explicitly.

- The Node and Bun runner expects `check.mjs` using `node:test` and
  either `run.mjs` or `index.html` at the exercise or demo root. Use
  erasable syntax in `.mts` files, including nested modules.
  Install the compiler with `npm ci --prefix runners/node` or
  `bun install --cwd runners/node --frozen-lockfile`.
- Qt uses `kind` values `console`, `module` or `preview`. Follow the QML
  `NN-name` folders and `lesson_NN` CMake targets. The preview uses
  `Main.qml` and `tst_lesson.qml`.
- For assembly, follow `workshops/asm` for source names and `cases.json`.
- Optional `demos` entries specify `name`, `title` and a free lowercase
  shortcut `key`. Reserve **i** for guides. Each demo has a matching
  `demos/<name>/` directory. Give it an independent example and check.

## Runner protocol

Use `runner_protocol: 2` for new workshops. Orrery sets
`ORRERY_PROTOCOL` to the declared version and runs the command directly
from the repository root, appending five arguments in order.

1. Action (`doctor`, `check`, `run`, `lint`, `demo` or `check-demo`).
2. Workshop root relative to the repository.
3. Lesson folder name or demo name.
4. Staged lesson directory or tracked demo directory.
5. Variant (`work`, `solution`, `starter`, `wrong` or `variants/<name>`).

Use the supplied directory. The `solution` variant also covers demos and
self-assessed examples. Keep `run` and `demo` interactive with ordinary
stdout and stderr. All other actions finish without user input or a UI.

For `doctor` the five arguments are `doctor ROOT RUNNER ROOT work`.
Probe the toolchain offline without running exercises or installing
dependencies. Report component versions, missing tools and setup hints.
Include an `actions` array listing the supported actions other than
`doctor`. Every workshop needs `check` and `run`. Include `lint` when
enabled and both demo actions for a workshop with demos. Orrery checks
the first usable runner in manifest order. Explicit overrides disable
fallback. The doctor probe has a ten-second timeout.

For each noninteractive action, write one UTF-8 JSON object to stdout
matching the [result schema][result]. Keep the full transcript in
`output`. Use one-based positions and paths relative to the exercise.
Keep codes stable, use a short teaching message and supply string values
for `expected` and `actual` when useful. For example, a rejected answer
could produce this result and exit with code 1.

```json
{
  "protocol": 2,
  "status": "failed",
  "summary": "Count repeated targets separately.",
  "diagnostics": [{
    "severity": "error",
    "code": "log.count",
    "message": "Count repeated targets separately.",
    "file": "src/count.mjs",
    "line": 3,
    "expected": "2",
    "actual": "1",
    "hint": "What happens if both observations name Vega?"
  }],
  "output": "Two observations of Vega produced one entry."
}
```

- Exit 0 with `passed`. Do not include error diagnostics.
- Exit 1 with `failed` for an exercise or lint failure.
- Exit 2 with `error` for a setup, runner or package problem.

Both failure statuses require a diagnostic. Only `failed` can satisfy a
negative example. Match the expected substring in the summary or a
diagnostic message. Text in `output` alone cannot satisfy the check.
Malformed responses and inconsistent exits are runner errors.

Protocol 1 remains available for existing runners. It uses the original
five arguments and plain output. Orrery checks executable availability
and the optional minimum version without invoking `doctor`. Validation
matches failure text against the combined output for these runners.

[result]: ../../../../schema/runner-result.schema.json

## Author commands

- `review` checks the manifest, package layout, curriculum, local links,
  fences, command examples and obvious answer leaks without a runner.
- `verify [id]` runs reference answers or self-assessed example checks.
- `validate [id]` runs the static review, then checks reference answers,
  examples, starters and declared variants against their expectations.
- Omit the ID on `verify` or `validate` to include all lessons and demos.
  These commands stage answers under `build/workshops/<slug>/`. Learner
  commands such as `check` and `complete` use `local/workshops/<slug>/`.
- `--json` adds command and workshop context to the runner result.
  Inspect `runners` and `selected` for a workshop's doctor report.
  Batch commands group their results under `results`. Each lesson's
  validation report contains its variant results with a `matched` flag.
