# 04 · Objects and properties

Start a night shift at the observatory. Run `./orrery qml run 04` and tap the
dark finder. Watch which shapes move together. The planet should stay in the
crosshairs when its size changes.

## Read the object tree

`import QtQuick` puts types such as `Item`, `Rectangle` and `Text` in scope. A
QML document describes a single root object. Here the root is a drawable
rectangle. Its visual children use local coordinates, with the origin at their
parent's upper left. Positive y points down. Plain `Item` provides geometry and
parenting without painting anything.

```qml
Rectangle {
    id: panel
    property int reading: 12
    Text {
        anchors.centerIn: parent
        text: "Reading " + panel.reading
    }
}
```

- `id` gives code in the component a name for an object. Write an unquoted
  identifier. The separate inherited `objectName` string lets the test locate
  an object at runtime.
- `property int` adds typed state, roughly like a C++ member with generated
  accessors and a change signal. An existing property such as `text` needs only
  a value.
- `parent` on an item means its visual parent. In this example the text is
  centered inside the rectangle. Its position follows the rectangle's size.
- `TapHandler` listens to pointer events on its parent. The engine executes the
  JavaScript in `onTapped` when Qt delivers a tap.

## Your edit

In `Main.qml`, set the initial `targetName` to `"Saturn"` and `diameter` to 96.
Center the planet in the finder with a single anchor. Leave the ring inside the
planet.

Run `./orrery qml check 04`. The check zooms and narrows the view, so fixed
coordinates will drift. For a small experiment, change the ring's `rotation`
and predict the direction of positive angles.
