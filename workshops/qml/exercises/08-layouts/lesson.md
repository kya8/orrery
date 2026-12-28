# 08 · Responsive layouts

Run `./orrery qml run 08`. Resize the window and flip Show details. The sunset
preview should absorb all spare space. The details card should keep its
preferred width.

## Give each item one geometry manager

An anchor constrains an edge or center relative to a sibling or parent. A `Row`
or `Column` positioner arranges children using their own sizes. A `RowLayout`
or `ColumnLayout` from `QtQuick.Layouts` also calculates child **sizes**.

```qml
RowLayout {
    anchors.fill: parent
    spacing: 12
    Rectangle {
        Layout.preferredWidth: 80
        Layout.fillHeight: true
    }
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
    }
}
```

Think of a C++ layout manager querying each child's size hints. The `Layout.*`
attached properties store those hints on each managed item. Preferred size
usually falls back to implicit size. A child opting into filling can grow or
shrink as space changes. An invisible child no longer occupies a slot.

The outer layout can anchor itself to the root. Avoid assigning anchors or
explicit geometry to children the layout manages directly. Their own internal
artwork can still anchor to them. Qt may defer layout work until it prepares
the next frame, which is why the check calls `waitForPolish`.

## Your edit

In `Main.qml` replace the two pairs of implicit sizes with layout hints.

- The sky should fill the available height and any width left over.
- The details card should prefer 144 pixels of width and match the row height.
  It should stay at its preferred width as the window grows.

Run `./orrery qml check 08`. Try a different `spacing` on the row. The sky
should still use the remaining width without any arithmetic in your code.
