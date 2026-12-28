# 06 · Reusable components

Run `./orrery qml run 06`. Tap the cards. Their outlines and the active preset
update, yet all the cards look alike. Read the three uses of `ModeCard` in
`Main.qml`, then open `ModeCard.qml`.

## Treat a component like a type

A QML file with an uppercase name defines a reusable type. A neighbor can see
it through the implicit directory import in this file-based preview. For a
built QML module, list the component among its `QML_FILES` too. Each instance
has its own object tree, bindings and IDs.

```qml
// Badge.qml
Rectangle {
    id: badge
    required property string label
    property bool dimmed: false
    implicitWidth: 120
    implicitHeight: 40
    opacity: dimmed ? 0.45 : 1
    Text {
        anchors.centerIn: parent
        text: badge.label
    }
}
```

A caller can now write `Badge { label: "Ready" }`. A `required` property must
be supplied when creating an instance. Think of a mandatory constructor
argument that stays available as a mutable property. Leave its initializer off
the declaration. Optional properties can supply defaults. An item can suggest
its preferred size with `implicitWidth` and `implicitHeight`. The caller can
still set an explicit width.

## Your edit

In **ModeCard.qml** make `title` and `accent` required inputs. Bind the inner
text and colored disc to them. Keep `selected` optional so a card can also be
used as a static label. Run `./orrery qml check 06`. The checks instantiate
cards with fresh data outside the row.

For an experiment, remove one title in `Main.qml`, preview it and read the
loading error. Restore the title afterward.
