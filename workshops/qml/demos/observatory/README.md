# Lunar Observatory

Run `./orrery qml demo` at the workspace root. Click **First quarter** and
**Last quarter**. Both show 50% illumination. Which property tells the drawing
to switch sides? Press **Play**, then drag the slider to pause and scrub
through the cycle.

This is an idealized 29.53-day cycle with the waxing side on the right. Day
zero is an arbitrary new moon. The phase name comes from the nearest of eight
equally spaced positions, so a "Full moon" can show slightly less than 100%
light.

## Follow one click through the program

1. [CMakeLists.txt](CMakeLists.txt) puts the three QML files and the C++ type
   in a module named `Lunar`. [main.cpp](main.cpp) loads its `Main` type. The
   engine owns the root window and outlives every event handled by
   `app.exec()`.
2. [Main.qml](Main.qml) creates one `Moon` instance. A `Repeater` gives each
   button its own `index`. First quarter is index 1, so clicking it assigns a
   quarter of `moon.period` to `moon.day`.
3. In [moon.hpp](moon.hpp), `QML_ELEMENT` makes the class available under its
   C++ name. The `WRITE` entry for `day` routes that assignment to `set_day`.
   The setter clamps the input, stores it and emits `dayChanged()` only on
   change.
4. Three properties use the same notification. QML re-evaluates bindings that
   read any of them. The slider follows `moon.day`, the title reads
   `moon.phase` and the percentage reads `moon.illumination`. For input we use
   `onMoved`, which fires on user interaction. A timer-driven change to the
   slider's value therefore leaves playback running.
5. [MoonFace.qml](MoonFace.qml) receives the light fraction and a separate
   `waxing` flag. Either change schedules a repaint. The illuminated edge
   traces a semicircle, then returns along half an ellipse.
   [Horizon.qml](Horizon.qml) paints the scenery on a separate canvas so a
   change in phase can leave the background alone.

## Make a prediction, then rebuild

- Change `moon.advance(0.04)` to `moon.advance(-0.04)`. Start at new moon and
  press **Play**. Trace the sign of the remainder in `advance`.
- In the large `MoonFace` in `Main.qml`, temporarily set `illumination: 0.5`.
  Switch between the two quarters. Repeat after removing `onWaxingChanged` in
  the drawing. Why can the text change while the pixels stay the same?
- Add a text readout for days until the next new moon using a QML binding.
  Decide what you want it to say on day zero.

## Build the same app independently

From the workspace root, use the same [Qt kit](../../docs/tooling.md)
and a separate build directory. Repeat the last two commands after edits
because the executable embeds its QML.

```sh
cmake -S workshops/qml/demos/observatory -B build/workshops/qml/lunar -G Ninja
cmake --build build/workshops/qml/lunar \
  --target observatory observatory_qmllint
./build/workshops/qml/lunar/observatory
```
