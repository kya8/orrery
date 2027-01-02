# Authoring an Orrery workshop

[Scaffolding](#scaffolding) · [Review](#review-and-validate) ·
[JSON reports](#json-reports) · [Package layout](#package-layout) ·
[Runner protocol](#runner-protocol)

Start with a skill learners can demonstrate. Choose an activity and
decide what will show that they understand it. Orrery handles navigation,
editable copies, progress and diffs. A runner executes examples and checks.

Use the [launcher setup](../README.md#start-learning) and run commands
from the repository root. The [authoring skill][skill] gives Codex the
same workflow and adds guidance on teaching and reviewing a lesson.

## Scaffolding

```sh
./orrery templates
./orrery new workshop weather --template js-ts --title "Weather station"
./orrery weather new lesson humidity --dry-run --json
./orrery weather new lesson humidity --title "Read the humidity"
./orrery weather new lesson forecast --completion confirm
```

`new workshop` requires a template and a fresh workshop slug. It copies
the package into `workshops/weather/`. Each bundled template includes a
teaching plan, two guides and two independent exercises. In
[the JS/TS template][sample], `wind` is editable and `snapshot` asks
for a prediction. Both already run with Node.js or Bun after setup.

`new lesson` copies the first example with the requested completion mode.
The default is `check`, so `humidity` starts with the editable wind
exercise. With `--completion confirm`, `forecast` starts with the snapshot
prediction. Replace the sample content, objectives, teaching
notes, checks and answers together. Update any hand-written course map.

- Supply the destination workshop by name or via `ORRERY_WORKSHOP`.
  Orrery matches the protocol and each destination runner's name and
  command. Pass `--template NAME` if several templates match.
- The existing workshop must pass `review`. Orrery adds a new exercise
  folder, updates `workshop.json` and appends notes to `curriculum.md`.
  Concepts introduced earlier move to `reinforces`.
- Both commands accept `--title` and `--dry-run`. A dry run previews
  paths without writing files. Applying the changes runs static review
  on the result. Neither command launches a runner.

## Review and validate

```sh
./orrery weather review
./orrery weather doctor
./orrery weather validate wind --json
./orrery weather -r node validate
./orrery weather -r bun validate
```

1. **Review** the whole package with `review`. This checks the manifest,
   concept order, curriculum coverage, files, Markdown fences, local links,
   command examples and obvious answer leaks. It uses no runner.
2. Read generated code, checks and runner commands before executing them.
   Try the task from the learner's perspective. Does the first hint lead
   to a useful experiment? Does feedback distinguish likely mistakes?
3. **Check setup** with `doctor`. Inspect missing tools and capabilities.
4. **Validate** one lesson while iterating. `verify` checks the reference
   answer or a self-assessed example. `validate` also runs static review
   and checks the starter and all declared [variants](#variants).
5. Omit the lesson ID to include all lessons and demos. Run the full
   validation once per declared runner. Ordinary discovery picks just
   one. Author checks stage copies under `build/workshops/<slug>/` and
   leave learner files and progress alone.

## JSON reports

Add `--json` to `templates`, `new`, `doctor`, `review`, `verify`, `validate`,
`check`, `complete` or `lint` to receive one object on stdout. Read
`status`, `summary`, `diagnostics` and `output` first. Exit 0 means success,
1 means an unmet exercise or validation expectation and 2 indicates
a command, package, runner or setup error.

| Command | Fields to inspect |
|---|---|
| `templates` | `templates` lists names, runners and completion modes |
| `new` | `dry_run`, `created` and `updated` describe file changes |
| Workshop `doctor` | `runners` lists probes and `selected` names the choice |
| `validate wind` | `results` lists variants and whether each `matched` |
| Batch commands | `results` holds one report per workshop, lesson or demo |

A deliberately wrong answer can have `status: failed` and `matched: true`.
The validation succeeds when every outcome matches. In a full workshop
report, look inside each lesson's `results` for its variants. CLI reports
add context beyond the [runner response schema][result].

## Package layout

Use the [version 1 schema][schema] and [sample manifest][manifest] to
create a workshop directly or adapt a scaffold. A package lives under
`workshops/<slug>/`. Use lowercase letters, digits and single hyphens.
Avoid purely numeric names and CLI commands.

| Path | Purpose |
|---|---|
| `workshop.json` | Audience, objectives, runners and ordered lessons |
| `curriculum.md` | Teaching plan with one section per lesson ID |
| `exercises/<name>/` | A self-contained activity and its checks |
| `shared/` | Optional inputs used by several lessons |
| `docs/<slug>.md` | Companion guide discovered by filename |
| `demos/<name>/` | Standalone example registered in the manifest |
| `README.md` | Workshop-specific setup, course map and guide links |

### Manifest and curriculum

Use `prerequisites` for assumed knowledge, `requires` for tools and
`objectives` for course outcomes. In the `lessons` array, give each
lesson one observable `objective`.

- Array order controls numbering. Use a unique, stable `id` in commands.
  Avoid numeric IDs and `all`. The unique `name`
  selects the exercise folder and learner copy. Keep both stable when
  reordering. For example, `wind` uses the folder `01-wind`.
- Use `introduces`, `reinforces` or both with nonempty
  lists of concept slugs. Introduce a concept once before reinforcing it.
- The `activity` slug describes what learners do, such
  as `predict`, `refactor` or `debug`. [Completion](#completion) controls
  how they record a pass.
- Use `chapter` to start a section and `short_title` for a
  narrow sidebar. Set `console` to true to show output after a run.
  Set `lint` to false for lessons without a static check.

Begin `curriculum.md` with `# Title` and explain the sequence. Reserve
each `## <id>` heading for one lesson's teaching notes. Include a likely
misconception and an example that exposes it. See the [JS/TS plan][plan].

### Exercise files

Start `lesson.md` with `# Title` and put instructions under `## Task`.
Give progressive hints in `hint.md`. Keep full answers and solution
links out of both files. Write Markdown lines under 80 columns. Qualify
commands with the workshop and a stable ID, as in `./orrery js-ts run budget`.

Place the starter, checks and support files alongside those documents.
Orrery stages the exercise recursively, excluding the two documents and
the root directories `solution/`, `wrong/` and `variants/`. Use regular
files and relative paths with forward slashes. Avoid dotfiles, symlinks,
case collisions and names ending in a space or period.

List common inputs relative to `shared/` in a lesson's `shared` array.
For example, the [event-order activity][events] stages
`shared/camera/trace.mjs` as `camera/trace.mjs`. Shared inputs cannot
overlap exercise files or be editable. After changing support files,
see [refreshing learner copies](../README.md#your-files-and-progress).

### Completion

- **`check`** is the default. List editable paths in `files` and supply
  exactly those paths under `solution/`. The answer must differ from
  the starter. Set `failure` to the expected diagnostic substring for a
  failing starter. Omit it for a working starter, such as a refactoring
  task. Learners must then edit at least one file and pass the checks.
- **`confirm`** requires `"files": []` and a working example with a check.
  Omit answer folders and `failure`, `wrong_failure` and `variants`.
  Invite a prediction or comparison. Learners press **Enter** or use
  `complete <id>` to confirm their understanding after exploring it.

### Variants

Override at least one editable file from the reference solution. Keep
its relative path and change its content. Every other editable file
comes from `solution/`. Checks and support files stay the same.

- Pair a rejected answer in `wrong/` with `wrong_failure`.
- Register each `variants/<name>/` under `variants` with a unique slug.
  Add `failure` for a rejected answer. Omit it for a valid alternative.

In [assembly lesson 05][budget], `reversed` swaps the operands and still
branches correctly. `branchless` computes the right value but skips the
conditional jump required by the task. See their [manifest entries][asm].

### Companion guides

Orrery discovers `docs/<slug>.md` in filename order without a manifest
entry. Start with `# Title` and a nonempty body. Use `##` sections, short
lists, fenced examples and relative links. Other assets can share the
directory. Link guides from the workshop README and check how they read
in the [terminal viewer](../README.md#companion-guides).

### Runners and demos

List runners in priority order with unique names and command arrays.
The first element is the executable, followed by fixed arguments.
An optional `minimum_version` requires `--version` output starting with
a number, optionally prefixed by `v`. Protocol 2 also requires a passing
setup probe with all required actions.

- [Node.js and Bun][js-runner] use `check.mjs` with `node:test` and either
  `run.mjs` or `index.html`. Use erasable syntax in `.mts` files.
- [Qt][qt-runner] uses `kind` values `console`, `module` or `preview`.
  Give each folder a unique numeric prefix of at least two digits, as
  in `01-kit`. Use the prefix in CMake targets such as `lesson_01`.
  Previews use `Main.qml` and `tst_lesson.qml`.
- [Assembly][asm-example] uses one source file per architecture and
  `cases.json` for inputs, results and diagnostic messages.
- Register demos under `demos` with `name`, `title` and a free lowercase
  shortcut `key`. Reserve **i** for guides. Supply a runnable example
  and a check for each demo.

### Adding a template

Create `templates/<name>/` with the same layout and schema. Supply one
independent example for each supported completion mode. Keep each
example's teaching notes under its own `## <id>` heading. Use these
placeholders only in the files that Orrery expands.

| File | Placeholders |
|---|---|
| `README.md` | `{{workshop}}`, `{{title}}` |
| `lesson.md`, `hint.md` | `{{workshop}}`, `{{id}}` |

Keep code and checks independent of package and lesson IDs. Generate
a fresh workshop, append each kind of lesson and validate the result
with every declared runner.

## Runner protocol

Use `"runner_protocol": 2` for new workshops. Orrery sets
`ORRERY_PROTOCOL` to the declared version and runs the configured
command from the repository root, appending five arguments.

1. Action (`doctor`, `check`, `run`, `lint`, `demo` or `check-demo`).
2. Workshop root relative to the repository.
3. Lesson folder name or demo name.
4. Staged lesson directory or tracked demo directory.
5. Variant (`work`, `solution`, `starter`, `wrong` or `variants/<name>`).

Use the supplied directory. The `solution` variant also covers demos
and verification of self-assessed examples. Keep `run` and `demo` live
with ordinary stdout and stderr. All other actions must finish without
user input or a UI.

### Setup probe

For `doctor`, the five arguments are `doctor ROOT RUNNER ROOT work`.
Report component versions, missing tools and fixes offline. Skip exercise
execution and dependency installation. The probe times out after ten
seconds. Return an `actions` array listing supported actions other than
`doctor`. Every workshop needs `check` and `run`. Include `lint` when
enabled and both demo actions for a workshop with demos.

Automatic selection stops at the first usable runner. The `doctor`
command inspects all candidates and reports which one would be chosen.
An explicit override restricts either operation to the selected runner.

### Results and diagnostics

For each noninteractive action, write one UTF-8 JSON object to stdout
matching the [result schema][result]. Include the transcript in `output`.
Use one-based positions, paths relative to the exercise, stable codes
and short teaching messages. Supply string values for `expected` and
`actual` when useful. For example, a runner might exit 1 and report

```json
{
  "protocol": 2,
  "status": "failed",
  "summary": "Keep zero when the sensor reports calm air.",
  "diagnostics": [{
    "severity": "error",
    "code": "wind.zero",
    "message": "Keep zero when the sensor reports calm air.",
    "file": "wind.mts",
    "line": 2,
    "expected": "0",
    "actual": "12",
    "hint": "How is calm air different from a missing reading?"
  }],
  "output": "Previous speed 12 km/h. Current speed 0 km/h."
}
```

| Exit | Status | Meaning |
|---|---|---|
| 0 | `passed` | Success with no error diagnostics |
| 1 | `failed` | Exercise or lint failure |
| 2 | `error` | Setup, runner or package problem |

Both failure statuses require a diagnostic. Only `failed` can satisfy
a negative example. Use a stable substring from the summary or a
diagnostic message across all declared runners. Text in `output` alone
cannot satisfy the check. Malformed responses and inconsistent exits
are runner errors.

Protocol 1 remains available for existing runners. It uses the original
five arguments and plain output. Orrery checks executable availability
and the optional minimum version without invoking `doctor`. Validation
matches failure text against combined stdout and stderr.

[skill]: ../.agents/skills/author-workshop/SKILL.md
[sample]: ../templates/js-ts/
[schema]: ../schema/workshop.schema.json
[manifest]: ../templates/js-ts/workshop.json
[plan]: ../workshops/js-ts/curriculum.md
[events]: ../workshops/js-ts/exercises/event-order/lesson.md
[budget]: ../workshops/asm/exercises/05-budget/lesson.md
[asm]: ../workshops/asm/workshop.json
[js-runner]: ../runners/node/run.mjs
[qt-runner]: ../runners/qt/Lessons.cmake
[asm-example]: ../templates/asm/exercises/01-elapsed/
[result]: ../schema/runner-result.schema.json
