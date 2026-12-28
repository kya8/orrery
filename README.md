# Orrery

Learn by fixing small, runnable programs. Each lesson opens with a task,
a deliberately incomplete starter and checks that run when you save.
Ask for a hint, compare with the reference answer or jump straight to a
later exercise.

- [QML and Qt](workshops/qml/README.md) · 15 lessons for C++ programmers.
  Build an observatory with Qt Quick and a C++ capture queue.
- [JavaScript and TypeScript](workshops/js-ts/README.md) · 11 lessons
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

## Practice

| Key | Action |
|---|---|
| ← → or l | Switch lessons or browse the course |
| 1–5 | Read the lesson, task, hints, output or diff |
| i | Browse companion guides or return to your lesson |
| e | Edit your copy in `VISUAL` or `EDITOR` |
| Enter | Check and start watching for saves |
| r or s | Run your version or the reference answer |
| ? or q | Show shortcuts or quit |

Use `--plain` for text output. Run `./orrery --help` for all commands
and `./orrery --version` to print the version.

Each workshop keeps its `exercises/` and `progress/` under
`local/workshops/<name>/`. Switching runners keeps your work. A single
`reset` discards edits to that lesson's starter files without prompting.
Added files survive a reset. Deleting `build/` leaves your work intact.

## Author a workshop

A workshop is a directory under `workshops/` with a `workshop.json`
manifest, lesson folders, optional guides in `docs/` and demos.
The shared engine handles navigation, staging, progress and diffs.
Each runner receives an action and a working directory.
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
./orrery qml verify
./orrery qml validate
./orrery js-ts validate
./orrery js-ts -r bun validate
```

`verify` checks reference answers and demos. `validate` also requires
each starter and any supplied wrong answer to fail with its expected
diagnostic. Append a lesson number to limit either command to one lesson.
These commands use separate build trees and leave learner files alone.

[format]: .agents/skills/author-workshop/references/format.md
