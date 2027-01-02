# Orrery

Orrery runs interactive programming workshops in your terminal. Edit a
program and check it on save, or predict what a working example will do
and compare your answer with the output. You can [author a workshop][author]
with or without AI. After setup, learning and validation work offline.

## Start learning

Choose a workshop for its setup instructions, course map and demos.

- [QML and Qt](workshops/qml/README.md) · Build an observatory with
  Qt Quick and a C++ capture queue.
- [JavaScript and TypeScript](workshops/js-ts/README.md) · Control a
  telescope from the console and browser with Node.js or Bun.
- [x86-64 assembly](workshops/asm/README.md) · Trace a camera routine
  and compare it with Arm and RISC-V implementations.

The launcher builds on first use with a C++23 compiler, CMake 3.25+,
Ninja and Qt Core 6.8+. Set `Qt6_ROOT` to your [desktop kit][kit] if
CMake cannot find it. Run commands from the repository root. On Windows,
use `.\orrery.ps1` in a Developer PowerShell matching your Qt kit.

```sh
./orrery workshops       # List installed workshops and runners
./orrery js-ts doctor    # Check the tools for one workshop
./orrery js-ts           # Start or resume it
./orrery --help          # See all commands and options
```

With no workshop selected, `./orrery` opens a picker in a terminal and
lists workshops in plain text or a pipe. To select one for your shell,
use `export ORRERY_WORKSHOP=js-ts` or `$env:ORRERY_WORKSHOP = 'js-ts'`
in PowerShell. You can then run `./orrery lessons` or `./orrery check 04`.
An explicit workshop always takes precedence.

## Choose a runner

A runner checks and executes the exercises. Orrery tries runners in
the order shown by `./orrery workshops` and picks the first that passes
setup checks. For JS/TS it tries Node.js 24+ and then Bun 1.5+. Install
[TypeScript][ts] once for both. A failed exercise keeps the same runner.

```sh
./orrery doctor                 # Selected workshop, or all if none is set
./orrery js-ts -r bun doctor    # Inspect just Bun
./orrery js-ts --runner bun     # Use Bun for this session
```

`-r` or `--runner` overrides `ORRERY_RUNNER`. Either pins one runner and
disables fallback. Choose a workshop when pinning a runner.

`doctor` reports installed versions, missing tools and suggested fixes.
It runs the configured runners offline without installing dependencies
or executing exercises. It cannot test browser behavior or JIT permissions.
The assembly runner's `uv` command may create an empty local environment.

## Companion guides

You can read the guides before installing a runner. Press **i** in the
picker or a lesson, **Enter** to open a guide, **← →** to switch guides
and **Esc** to go back. Use `--plain` for text output.

```sh
./orrery js-ts docs                 # Browse guides
./orrery asm docs asm-for-cpp       # Open a guide by name
./orrery qml --plain docs tooling   # Print the Markdown
```

## Practice

Find lesson numbers and stable IDs with `./orrery js-ts --plain lessons`.
For example, `budget` and `01` select the same lesson. Open it in the
terminal and press **e** to edit your copy. How you launch the lesson
determines what happens when it passes.

| Command | What happens after a pass |
|---|---|
| `./orrery js-ts` | Advance after two seconds. Press any key to stay. |
| `./orrery js-ts budget` | Stay on this lesson. |
| `./orrery js-ts watch budget` | Exit after this lesson passes. |

These modes check on save. `show` and `hint` start in reading mode.
Press **Enter** to check and start watching. If the starter already
works, make the requested edit before checking.

| Key | Action |
|---|---|
| ← → or l | Switch lessons or browse the course |
| 1–5 | Read the lesson, task, hints, output or diff |
| e | Open your files in `VISUAL` or `EDITOR` |
| r or s | Run your version or the reference answer |
| v or o | Run static checks or read diagnostics in Output |
| D | Check runner setup |
| ? or q | Show shortcuts or quit |

For a self-assessed activity, predict the result, run the example and
compare. Press **Enter** when ready, or use `complete` with its ID.
Running the example or checking all lessons never confirms it for you.

```sh
./orrery js-ts show event-order
./orrery js-ts run event-order
./orrery js-ts complete event-order
```

## Your files and progress

Orrery stores exercises and progress under `local/workshops/<slug>/`.
Switching runners or deleting `build/` keeps your work. Editing a passed
lesson reopens it. A tool or setup error leaves recorded progress alone.

- `./orrery js-ts refresh budget` updates checks and shared files after
  a workshop update. It preserves editable files and saves old support
  files under `backups/`. Check again to record progress.
- `./orrery js-ts check all` rechecks learner copies across the course.
- `./orrery js-ts reset budget` **discards edits without prompting**.
  It restores the starter files and clears that lesson's progress.
  Added files survive. `reset all` asks for confirmation first.

## Author a workshop

Run `./orrery templates` to see runnable starting points. Follow the
[authoring guide][author] to create workshops and lessons, review
examples, read [JSON reports][reports] or [add a runner][protocol].
For AI-assisted work, try the [Codex skill][skill] with a specific goal.

> Use $author-workshop to add a JS/TS lesson on cancelling a pending
> observation. Check what happens if the observation already finished.

[kit]: workshops/qml/docs/tooling.md#select-a-kit
[ts]: workshops/js-ts/README.md#install-typescript
[author]: docs/authoring.md
[reports]: docs/authoring.md#json-reports
[protocol]: docs/authoring.md#runner-protocol
[skill]: .agents/skills/author-workshop/SKILL.md
