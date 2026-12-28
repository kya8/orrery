# QML Workshop

Build a small observatory, one working piece at a time. The course assumes
you know C++ and starts with Qt from scratch. All 15 lessons, hints, reference
answers and both demos live here locally.

## Start here

Run all commands from the [repository root](../../README.md).
In a terminal, `./orrery` opens the workshop picker unless you've set
`ORRERY_WORKSHOP`. Use `./orrery qml` to open QML regardless of that setting.

Use C++23, CMake 3.25+, Ninja and desktop Qt 6.8+ with Quick, Quick Controls,
Quick Test and the QML tools. If Qt is outside CMake's search paths, set
`Qt6_ROOT` to the kit directory containing `bin`, `lib` and `qml` before
the first build. Replace the example path with your own.

On macOS and Linux, run

```sh
export Qt6_ROOT="/path/to/your/qt-kit"
./orrery qml
```

On Windows, open a Developer PowerShell for Visual Studio in Windows
Terminal. Match the compiler architecture to your Qt kit. Run

```powershell
$env:Qt6_ROOT = 'C:\path\to\your\qt-kit'
.\orrery.ps1 qml
```

Use `.\orrery.ps1 qml` wherever this guide shows `./orrery qml`. Run
`.\orrery.ps1 qml verify` to check all reference answers. The TUI needs a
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
./orrery qml 04
```

Tap the finder, then center the planet in
`local/exercises/04-objects/Main.qml`. The preview rebuilds the scene
on each QML save. The check zooms and resizes it to catch fixed coordinates.
`./orrery qml 04` stays open after a pass. Use `./orrery qml watch 04` to exit
when that exercise passes.

## Course map

Read [Qt for a C++ programmer](docs/qt-for-cpp.md) for a short orientation
or follow the links as you go. Each exercise stands on its own.

| # | Lesson | What you'll make work |
|---|---|---|
| 01 | [Pack a resource with CMake][01] | A station ID in the executable |
| 02 | [Send a signal through the event loop][02] | Two pulses in order |
| 03 | [Trace a module and use qmllint][03] | Explicit QML property lookups |
| 04 | [Objects and properties][04] | A planet centered through zooms |
| 05 | [Live bindings][05] | A responsive exposure budget |
| 06 | [Reusable components][06] | Preset cards with required inputs |
| 07 | [Signals and handlers][07] | A shutter that counts bursts |
| 08 | [Responsive layouts][08] | A resizable sky view and details panel |
| 09 | [Models and delegates][09] | A selectable observing list |
| 10 | [States and transitions][10] | An animated observatory roof |
| 11 | [A writable exposure][11] | A C++ property that keeps QML in sync |
| 12 | [A frame budget in C++][12] | Invokable methods and formatted results |
| 13 | [Shutter signals][13] | A complete QML → C++ → QML round trip |
| 14 | [Targets, rows and roles][14] | A live list backed by a C++ vector |
| 15 | [Build a capture queue][15] | Automatic and manual capture |

[01]: exercises/01-kit/lesson.md
[02]: exercises/02-events/lesson.md
[03]: exercises/03-tools/lesson.md
[04]: exercises/04-objects/lesson.md
[05]: exercises/05-bindings/lesson.md
[06]: exercises/06-components/lesson.md
[07]: exercises/07-signals/lesson.md
[08]: exercises/08-layouts/lesson.md
[09]: exercises/09-delegates/lesson.md
[10]: exercises/10-states/lesson.md
[11]: exercises/11-properties/lesson.md
[12]: exercises/12-methods/lesson.md
[13]: exercises/13-connections/lesson.md
[14]: exercises/14-model/lesson.md
[15]: exercises/15-capstone/lesson.md

## Two complete examples

**[Lunar Observatory](demos/observatory/README.md)** · `./orrery qml demo`

Scrub through a simulated lunar month. Follow one click from a QML preset
to C++ and back to the canvas. A good first look before lesson 01 or a
standalone project to explore after lesson 15.

![A waxing gibbous moon above the playback controls](docs/observatory.png)

**[Binding bench](demos/bindings/README.md)** · `./orrery qml demo bindings`

After 05, freeze the right meter, change the gain and restore its binding.
After 11, come back to see how C++ supplies an existing object to QML.

![The live meter reads 16% while the frozen meter holds 65%](docs/bindings.png)

## Working at your own pace

| Command | Result |
|---|---|
| `./orrery qml lessons` | See progress. Lessons are never locked. |
| `./orrery qml show 07` | Read the task and see which files to edit. |
| `./orrery qml edit 07` | Open the lesson files in your editor. |
| `./orrery qml hint 07` | Get increasingly specific suggestions. |
| `./orrery qml check 07` | Check just this lesson and record a pass. |
| `./orrery qml lint 07` | Get static diagnostics for the views. |
| `./orrery qml run 07` | Run your current version. |
| `./orrery qml solution 07` | Run the solution without changing your files. |
| `./orrery qml diff 07` | Compare your work with the answer line by line. |
| `./orrery qml reset 07` | Restore lesson 07 and clear its progress. |
| `./orrery qml reset all` | Reset every lesson after confirmation. |
| `./orrery qml check all` | Recheck all lessons. Unfinished ones will fail. |
| `./orrery qml verify` | Build and check each reference answer in isolation. |

Omit the number to use the first unfinished lesson. `verify` defaults to
all answers. Without a terminal, `./orrery qml` prints the next lesson once.
In a terminal, `show`, `hint` and `lessons` open the reader. Use
`./orrery qml --plain show 07` for text output. Piping output keeps the text
interface automatically. Set `NO_COLOR=1` for a monochrome interface.

**Your work** · `./orrery qml show 07` creates your copy in
`local/exercises/07-signals/`. Running, watching or checking a lesson also
prepares it automatically. Only missing files are copied. Leave
`tst_lesson.qml` intact so the checks keep working.

**Starting over** · `./orrery qml reset` restores the first unfinished lesson.
Use a number to reset a specific lesson, including one you've passed.
A single reset discards edits to that lesson's starter files and clears
its progress without prompting. `./orrery qml reset all` asks once before
restoring every lesson and clearing all progress. Enter `y` or `yes` to
confirm, or press Enter to cancel. Both commands keep files you added.

Git ignores both your copies and the progress records in `local/progress/`.
They survive clearing `build/`. Further edits reopen a passed lesson.
You can rebuild progress with `./orrery qml check all`. The tracked starters
and answers in `workshops/qml/exercises/` supply the separate reference build.

**Reloading** · Lessons 04–15 reload on QML saves and reset the scene's
runtime state. Restart `./orrery qml run NN` after changing C++ or CMake.
Lesson 03 and the two demos embed their QML, so rerun them after any edit.
