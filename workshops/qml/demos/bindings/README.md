# Binding bench

Run `./orrery qml demo bindings` from the workspace root. Both meters start at
65%. Press **Freeze B** while they agree. Move the gain slider to 20%, then
press **Rebind B**. Predict what B will do on the next movement.

## What changed when both numbers still said 65?

Each [Meter](Meter.qml) starts with the same expression in
[Main.qml](Main.qml).

```qml
reading: root.gain.value
```

QML evaluates the expression and tracks its dependencies. Moving the slider
invokes the C++ setter via `onMoved`. When the value changes,
`Gain::valueChanged()` tells QML to update the dependent expressions.

**Freeze B** executes an assignment in a JavaScript handler.

```js
output.reading = root.gain.value
```

That assignment stores the current integer and removes B's binding, even if the
integer stays the same. A remains subscribed. The `frozen` flag only controls
the labels and buttons. Delete the assignment and see whether the label still
tells the truth.

**Rebind B** installs a new expression. QML evaluates it immediately and tracks
future changes again.

```js
output.reading = Qt.binding(() => root.gain.value)
```

## Who owns the gain control?

[main.cpp](main.cpp) constructs `Gain` on the stack before the engine. The
engine receives a pointer in its initial property map, so both meters see the
same object. Reverse destruction order keeps it alive until the engine has
destroyed its QML objects.

[Gain](gain.hpp) uses `QML_ELEMENT` to expose its type and `QML_UNCREATABLE` to
reserve construction for C++. The root declares `required property Gain gain`.
Misspell the key in `setInitialProperties`, rebuild, and inspect the startup
diagnostic. Restore it afterward.

For a final experiment, edit the rebind expression to return
`100 - root.gain.value`. Before you run it, predict when both meters will
display the same percentage. Rerun `./orrery qml demo bindings` after edits to
rebuild the embedded QML.
