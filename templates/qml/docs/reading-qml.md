# Read a Qt Quick item tree

In many languages, creating two objects takes two constructor calls.
In QML, nesting a visual item inside another makes it a child. The
child measures its position from the parent's top left corner.

```qml
import QtQuick

Rectangle {
    width: 200
    height: 120
    color: "ivory"
    Rectangle {
        x: 20
        y: 30
        width: 60
        height: 40
        color: "navy"
    }
}
```

## Trace the shape

Draw the outer rectangle. Move 20 units right and 30 down to find
the navy rectangle. Where is its bottom edge? Add its height to its
vertical position to get 70.

Now change just the outer height to 160. The navy rectangle keeps its
position and size. Its bottom edge stays at 70, and the gap below it
grows from 50 to 90.
