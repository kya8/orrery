# 05 · Live bindings

Run `./orrery qml run 05` and drag the sliders. The initial estimate is
plausible. It goes stale as soon as either control changes.

## Store the inputs, derive the rest

A property initialized with an expression has a **binding**. As the engine
evaluates it, it records which observable properties were read. A change to one
of them can trigger a new evaluation. The same mechanism can propagate changes
through several bindings.

```qml
property int boxes: 4
property int piecesPerBox: 12
readonly property int pieces: boxes * piecesPerBox
```

Think of a C++ getter computing a value on demand, with the extra benefit that
observers can learn when the result changes. `readonly` protects the binding
against outside assignment. Its value can still vary. On a writable property,
an imperative assignment such as `label.text = "done"` replaces any previous
binding. Prefer updating the inputs instead.

`QtQuick.Controls.Basic` supplies a styled `Slider`. The sliders already own
the two inputs. Follow `frameSlider.value` through the read-only `frames`
property to see how the frame label stays current. JavaScript arithmetic is
available in binding expressions, including floating-point division with `/`.

## Your edit

In `Main.qml`, make the two TODOs live bindings.

1. Express `duration` in seconds using the frame count and seconds per frame.
2. Set the inner bar's width to the fraction of the 240-second budget used,
   scaled by the outer bar's current width. The fill must stop at 100% even
   when the readout exceeds 240.

Run `./orrery qml check 05`. Then try eight frames at 30 seconds and nine at
30. Resize the window. Which binding reads a width, and which one can stay
unchanged?
