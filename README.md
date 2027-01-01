# Orrery

Learn by experimenting with small programs. Predict the output, build
a feature, repair a mistake or explore a working example. Each lesson
has a task, progressive hints and a way to check your understanding.
Jump straight to any exercise.

- [QML and Qt](workshops/qml/README.md) · 15 lessons for C++ programmers.
  Build an observatory with Qt Quick and a C++ capture queue.
- [JavaScript and TypeScript](workshops/js-ts/README.md) · 12 lessons
  using Node.js and npm or Bun. Drive an exposure meter, check incoming
  data and schedule an observing session.
- [x86-64 assembly](workshops/asm/README.md) · 15 lessons including Arm
  and RISC-V. Trace instructions, process camera pixels and schedule
  exposures on three emulated CPUs.

## Start learning

Run commands from the repository root. Orrery builds on first launch
with C++23, CMake 3.25+, Ninja and Qt Core 6.8+. Set `Qt6_ROOT` to your
desktop kit if CMake cannot find it. Each course guide lists its
additional tools.

On macOS and Linux use `./orrery`. On Windows use `.\orrery.ps1` from a
Developer PowerShell matching your Qt kit.

```sh
./orrery                     # Pick a workshop
./orrery workshops           # List courses, lesson and guide counts, runners
./orrery doctor              # Check setup before starting a workshop
./orrery qml                 # Resume QML
./orrery js-ts 04            # Open one lesson
./orrery js-ts edit 04       # Open its files in your editor
```

There is no default workshop. Set `ORRERY_WORKSHOP` to choose one for
your shell. A positional workshop name always overrides it.

```sh
export ORRERY_WORKSHOP=js-ts
./orrery                     # Resume JavaScript and TypeScript
./orrery lessons             # Browse progress
./orrery 04                  # Open lesson 04
./orrery check 04            # Check your work
./orrery qml hint 07         # Read a QML hint
```

In PowerShell set `$env:ORRERY_WORKSHOP = 'js-ts'`. With no selection,
an interactive launch opens the picker. In plain text or a pipe it lists
workshops. Commands that need a workshop require an explicit selection.

## Companion guides

Press **i** in the workshop picker or during a lesson to browse Docs.
Open a guide with **Enter**, switch guides with **← →** and use **Esc**
to go back. You can read before installing a workshop's runner.

```sh
./orrery js-ts docs                 # Browse the JavaScript and TS guides
./orrery asm docs asm-for-cpp       # Open a guide by name
./orrery qml --plain docs tooling   # Print the Markdown
```

## Choose a runner

Orrery tries runners in the order shown by `./orrery workshops`. For
JS/TS it looks for Node.js 24+ on `PATH`, then Bun 1.5+. If only Bun is
available, `./orrery js-ts` uses it automatically. Follow the
[JS/TS setup](workshops/js-ts/README.md) to install the compiler once.

Use `-r` or `--runner` to override `ORRERY_RUNNER` for one command.
An explicit selection must be usable. A failed exercise never triggers
a retry with another runtime.

```sh
./orrery js-ts -r bun
./orrery js-ts --runner node check 04
```

## Check your setup

`doctor` checks the selected workshop, or all workshops if none is
selected. It lists usable runners, versions, missing tools and fixes.
Without an override, one ready runner per workshop is enough. Orrery
uses the same checks to select a runner before an exercise starts.

```sh
./orrery doctor
./orrery js-ts doctor
./orrery js-ts -r bun doctor
./orrery qml doctor --json
```

The checks run offline after the launcher builds. They start the
configured runners without installing dependencies or running learner
code. They cannot verify browser behavior or permission to execute
emulated instructions. The assembly runner's `uv` command can create
an empty local virtual environment on first use.

## Practice

Choose lessons by number or stable ID. For example,
`./orrery js-ts show budget` opens the same lesson as
`./orrery js-ts show 01`. See both in `./orrery js-ts --plain lessons`.

Editable exercises check your changes on save. Some begin with a
working example. Try the task and save a change before checking it.
For a prediction exercise, compare your reasoning with the output.
Press **Enter** or use `complete` to record your own assessment.
Opening, running or batch checking an example never confirms it.

```sh
./orrery js-ts show event-order
./orrery js-ts run event-order
./orrery js-ts complete event-order
```

| Key | Action |
|---|---|
| ← → or l | Switch lessons or browse the course |
| 1–5 | Read the lesson, task, hints, output or diff |
| i | Browse companion guides or return to your lesson |
| D | Check runner setup in the Output tab |
| v or o | Run static checks or read the full output |
| e | Edit your copy in `VISUAL` or `EDITOR` |
| Enter | Check your work or confirm a self-assessed activity |
| r or s | Run your version or the reference answer |
| ? or q | Show shortcuts or quit |

Use `--plain` for text output. Run `./orrery --help` for all commands
and `./orrery --version` to print the version.

When a check fails, look for the source location, expected and actual
values, or a suggested fix in Output. A tool or setup error leaves
previously recorded progress alone.

Each workshop keeps its `exercises/` and `progress/` under
`local/workshops/<name>/`. Switching runners keeps your work. A single
`reset` discards edits to that lesson's starter files without prompting.
Added files survive a reset. Deleting `build/` leaves your work intact.

If a lesson's checks or shared inputs change, update them with
`./orrery js-ts refresh budget` (substitute your workshop and lesson).
This keeps your edits and saves old support files in the workshop's
local `backups/` directory. Check the lesson again to record progress.

## Author a workshop

Start with a `curriculum.md` teaching plan. Describe the audience,
objectives, activities and concept progression in `workshop.json`.
The [versioned schema](schema/workshop.schema.json) also defines the
files and checks for each lesson. See the [JS/TS curriculum][plan]
for an example. Packages can include nested files, shared resources,
guides in `docs/` and standalone demos.

The shared engine handles navigation, staging, progress and diffs.
Each runner receives an action and a working directory. The
[runner protocol][protocol] defines setup checks and diagnostics.
The Qt runner uses CMake and CTest.
The JavaScript runner uses Node or Bun and the same TypeScript compiler.

Use the [authoring skill](.agents/skills/author-workshop/SKILL.md) in
Codex or follow the [package format][format] directly. For example, ask

> Use $author-workshop to add a lesson on cancelling a pending observation
> for a C++ programmer learning JavaScript. Check what happens when the
> observation has already finished.

Review generated code before running it.
Learning and validation require no AI service.

```sh
./orrery qml review
./orrery qml verify
./orrery qml validate
./orrery js-ts validate
./orrery js-ts -r bun validate
```

- `review` checks the manifest, concept order, curriculum coverage,
  files, local Markdown links and Orrery command examples. It needs
  no workshop runner. Authors still review teaching quality and check
  that the examples and diagnostics match the promised skill.
- `verify` runs reference answers, self-assessed examples and demos.
- `validate` combines both passes and tests editable starters and
  additional answers. Each can pass or fail with a specified diagnostic.

Append a lesson ID to `verify` or `validate` to limit runner checks.
Author checks leave learner files and progress alone.

For scripts and AI authoring, add `--json` to `doctor`, `review`,
`verify`, `validate`, `check`, `complete` or `lint`. The command emits a
single object with a status, summary, diagnostics and captured output.
Batch reports include individual `results`. Exit codes are 0 for success,
1 for an unmet exercise or validation expectation and 2 for a tool,
setup or command error.

```sh
./orrery asm validate budget --json
./orrery js-ts --runner bun check budget --json
```

[plan]: workshops/js-ts/curriculum.md
[format]: .agents/skills/author-workshop/references/format.md
[protocol]: .agents/skills/author-workshop/references/format.md#runner-protocol
