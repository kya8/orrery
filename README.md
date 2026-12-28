# QML Workshop

Build a small observatory, one working piece at a time. The course assumes
you know C++ and starts with Qt from scratch. All 15 lessons, hints, reference
answers and both demos live here locally.

## Start here

Use C++23, CMake 3.25+, Ninja and desktop Qt 6.8+ with Quick, Quick Controls,
Quick Test and the QML tools. If Qt is outside CMake's search paths, set
`Qt6_ROOT` to the kit directory containing `bin`, `lib` and `qml` before
the first build. Replace the example path with your own.

On macOS and Linux, run

```sh
export Qt6_ROOT="/path/to/your/qt-kit"
./learn
```

On Windows, open a Developer PowerShell for Visual Studio in Windows
Terminal. Match the compiler architecture to your Qt kit. Run

```powershell
$env:Qt6_ROOT = 'C:\path\to\your\qt-kit'
.\learn.ps1
```

Use `.\learn.ps1` wherever this guide shows `./learn`. For example, run
`.\learn.ps1 verify` to check all reference answers. The TUI needs a
modern terminal with virtual terminal input and output.

To switch kits or set up an IDE, see [Builds and tools](docs/tooling.md).

The first launch builds the C++23 terminal interface in `build/tui/`.
It opens the first unfinished lesson and checks your work on save.
**Your first failure is intentional.** In
[lesson 01](exercises/01-kit/lesson.md) you'll teach CMake to pack the
missing station identifier. Edit the local file shown below the lesson
title. A pass advances to the next unfinished lesson after two seconds.
Press any key during that pause to stay.

| Keys | Action |
|---|---|
| ↑ ↓ or j k | Scroll the current page. Page Up and Page Down also work. |
| ← → or l | Switch lessons or browse the course. Enter opens a lesson. |
| 1–5 or Tab | Switch between Lesson, Task, Hints, Output and Diff. |
| e | Open the listed files in your editor (`VISUAL` or `EDITOR`). |
| Enter | Check now and watch for edits. |
| r or s | Run your version or the solution. Press again to close. |
| m or b | Launch Lunar Observatory or Binding bench. |
| ? or q | Show shortcuts or quit. |

The default editor is Notepad on Windows and `vi` on Unix. You can also
scroll with the mouse wheel and click tabs, lessons, files and controls.

Prefer to see QML first? Open lesson 04 and press **r** to preview it.

```sh
./learn tui 04
```

Tap the finder, then center the planet in
`local/exercises/04-objects/Main.qml`. The preview rebuilds the scene
on each QML save. The check zooms and resizes it to catch fixed coordinates.
`./learn tui 04` stays open after a pass. Use `./learn watch 04` to exit
when that exercise passes.

## Course map

Read [Qt for a C++ programmer](docs/qt-for-cpp.md) for a short orientation
or follow the links as you go. Each exercise stands on its own.

| # | Lesson | What you'll make work |
|---|---|---|
| 01 | [Pack a resource with CMake](exercises/01-kit/lesson.md) | A station identifier that follows the executable |
| 02 | [Send a signal through the event loop](exercises/02-events/lesson.md) | Two deferred beacon pulses in the right order |
| 03 | [Trace a module and use qmllint](exercises/03-tools/lesson.md) | A compiled QML console with explicit property lookups |
| 04 | [Objects and properties](exercises/04-objects/lesson.md) | A planet that stays centered through zooms |
| 05 | [Live bindings](exercises/05-bindings/lesson.md) | A responsive exposure budget |
| 06 | [Reusable components](exercises/06-components/lesson.md) | Preset cards with required inputs |
| 07 | [Signals and handlers](exercises/07-signals/lesson.md) | A shutter that counts bursts |
| 08 | [Responsive layouts](exercises/08-layouts/lesson.md) | A resizable sky view and details panel |
| 09 | [Models and delegates](exercises/09-delegates/lesson.md) | A selectable observing list |
| 10 | [States and transitions](exercises/10-states/lesson.md) | An animated observatory roof |
| 11 | [A writable exposure](exercises/11-properties/lesson.md) | A C++ property that keeps QML in sync |
| 12 | [A frame budget in C++](exercises/12-methods/lesson.md) | Invokable calculations and formatted results |
| 13 | [Shutter signals](exercises/13-connections/lesson.md) | A complete QML → C++ → QML round trip |
| 14 | [Targets, rows and roles](exercises/14-model/lesson.md) | A live list backed by a C++ vector |
| 15 | [Build a capture queue](exercises/15-capstone/lesson.md) | A queue with automatic and manual capture |

## Two complete examples

**[Lunar Observatory](demos/observatory/README.md)** · `./learn demo`

Scrub through a simulated lunar month. Follow one click from a QML preset
to C++ and back to the canvas. A good first look before lesson 01 or a
standalone project to explore after lesson 15.

![A waxing gibbous moon above the observatory and playback controls](docs/observatory.png)

**[Binding bench](demos/bindings/README.md)** · `./learn demo bindings`

After 05, freeze the right meter, change the gain and restore its binding.
After 11, come back to see how C++ supplies an existing object to QML.

![The live meter reads 16 percent while the frozen meter holds 65 percent](docs/bindings.png)

## Working at your own pace

| Command | Result |
|---|---|
| `./learn list` | See progress. Lessons are never locked. |
| `./learn show 07` | Read the task and see which files to edit. |
| `./learn hint 07` | Get increasingly specific suggestions. |
| `./learn check 07` | Check just this lesson and record a pass. |
| `./learn lint 07` | Get static diagnostics for the views. |
| `./learn run 07` | Run your current version. |
| `./learn solution 07` | Run the completed version without changing your files. |
| `./learn diff 07` | Compare your work against the answer, line by line. |
| `./learn reset 07` | Restore lesson 07 and clear its progress. |
| `./learn reset all` | Reset every lesson after confirmation. |
| `./learn check all` | Recheck your whole course. Expect failures for unfinished lessons. |
| `./learn verify` | Build and check every reference answer in isolation. |

Omit the number to use the first unfinished lesson. `verify` defaults to
all answers. Without a terminal, plain `./learn` prints the next lesson once.
In a terminal, `show`, `hint` and `list` open the reader. Use
`./learn --plain show 07` for text output. Piping output keeps the text
interface automatically. Set `NO_COLOR=1` for a monochrome interface.

**Your work** · `./learn show 07` creates your copy in
`local/exercises/07-signals/`. Running, watching or checking a lesson also
prepares it automatically. Only missing files are copied. Leave
`tst_lesson.qml` intact so the checks keep working.

**Starting over** · `./learn reset` restores the first unfinished lesson.
Use a number to reset a specific lesson, including one you've passed.
A single reset discards edits to that lesson's starter files and clears
its progress without prompting. `./learn reset all` asks once before
restoring every lesson and clearing all progress. Enter `y` or `yes` to
confirm, or press Enter to cancel. Both commands keep files you added.

Git ignores both your copies and the progress records in `local/progress/`.
They survive clearing `build/`. Further edits reopen a passed lesson.
You can rebuild progress with `./learn check all`. The tracked starters
and answers in `exercises/` supply the separate reference build.

**Reloading** · Lessons 04–15 reload on QML saves and reset the scene's
runtime state. Restart `./learn run NN` after changing C++ or CMake. Lesson
03 and the two demos embed their QML, so rerun them after any source edit.
