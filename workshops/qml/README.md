# QML and Qt

Build an observatory with Qt Quick and connect its controls to C++
objects. Start with resources and signals or jump to a live QML
preview. No prior Qt experience is required.

[Qt for a C++ programmer](docs/qt-for-cpp.md) ·
[Builds and tools](docs/tooling.md)

## Start here

Follow the [launcher setup](../../README.md#start-learning). Your
[desktop kit](docs/tooling.md#select-a-kit) also needs Qt Quick,
Quick Controls, Quick Test and the QML tools.

If you used the earlier layout, move `exercises/` and `progress/` from
`local/` into `local/workshops/qml/` before starting. Keep any newer
files already in the destination.

```sh
./orrery qml doctor
./orrery qml
```

In [lesson 01][01], the missing station identifier is intentional.
Edit the local CMake file to pack the resource into the executable.

To see QML first, run `./orrery qml 04` and press **r**. Tap the finder,
then center the planet in
`local/workshops/qml/exercises/04-objects/Main.qml`. The check zooms
and resizes the scene to catch fixed coordinates.

## Course map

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

Lessons 04–15 reload on QML saves and reset the scene's runtime state.
Restart the preview after changing C++ or CMake. Lesson 03 and the demos
embed their QML, so rerun them after any edit.

Leave `tst_lesson.qml` intact. To investigate a failing view, compare
`./orrery qml lint 07` with the
[shutter test walkthrough](docs/tooling.md#follow-a-failing-check).
See [Practice](../../README.md#practice) for shared controls.
