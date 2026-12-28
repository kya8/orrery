# QML Workshop

Start with Qt resources and signals in C++, then connect a Qt Quick
interface to your own C++ objects. No prior Qt experience is required.

## Start here

Follow the [Orrery setup guide](../../README.md#start-learning). Your
desktop Qt kit also needs Qt Quick, Quick Controls, Quick Test and the
QML tools. For kit selection and IDE setup, see
[Builds and tools](docs/tooling.md). Press **i** in the workshop or run
`./orrery qml docs` to browse the guides.

If you have QML work from the earlier layout, move the `exercises/` and
`progress/` folders from `local/` into `local/workshops/qml/` before
starting. Keep any newer files already in the destination.

**Your first failure is intentional.** In
[lesson 01](exercises/01-kit/lesson.md) you'll teach CMake to pack the
missing station identifier. Edit the local file shown below the lesson
title. A pass advances to the next unfinished lesson after two seconds.
Press any key during that pause to stay.

Prefer to see QML first? Open lesson 04 and press **r** to preview it.

```sh
./orrery qml 04
```

Tap the finder, then center the planet in
`local/workshops/qml/exercises/04-objects/Main.qml`. The preview rebuilds
the scene on each QML save. The check zooms and resizes it to catch fixed
coordinates.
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

Press **m** for Lunar Observatory or **b** for Binding bench.

**[Lunar Observatory](demos/observatory/README.md)** · `./orrery qml demo`

Scrub through a simulated lunar month. Follow one click from a QML preset
to C++ and back to the canvas. A good first look before lesson 01 or a
standalone project to explore after lesson 15.

![A waxing gibbous moon above the playback controls](docs/observatory.png)

**[Binding bench](demos/bindings/README.md)** · `./orrery qml demo bindings`

After 05, freeze the right meter, change the gain and restore its binding.
After 11, come back to see how C++ supplies an existing object to QML.

![The live meter reads 16% while the frozen meter holds 65%](docs/bindings.png)

## Editing and checking QML

See [Practice](../../README.md#practice) for the shared controls.
To inspect an exercise, run `./orrery qml show 07`. This prepares any
missing files in `local/workshops/qml/exercises/07-signals/`. Leave
`tst_lesson.qml` intact so the checks keep working. Use
`./orrery qml lint 07` to get static diagnostics for the views.

Lessons 04–15 reload on QML saves and reset the scene's runtime state.
Restart `./orrery qml run NN` after changing C++ or CMake. Lesson 03
and the two demos embed their QML, so rerun them after any edit.

Editing a passed lesson reopens it. Run `./orrery qml check all` to
rebuild progress. Unfinished lessons will fail. To start over entirely,
`./orrery qml reset all` asks for confirmation before restoring all
starters and clearing progress.
