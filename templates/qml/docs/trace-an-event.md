# Trace a click in Qt Quick

A tile displays a count, but clicking it seems to do nothing. Follow
one event from the pointer to the updated number. A temporary
`console.log` in the handler lets you inspect the state in the terminal.

```qml
import QtQuick

Rectangle {
    id: tile
    width: 160
    height: 100
    property int count: 0

    Text {
        anchors.centerIn: parent
        text: String(tile.count)
    }

    MouseArea {
        width: 40
        height: 100
        onClicked: {
            tile.count += 1
            console.log("count", tile.count)
        }
    }
}
```

## Locate the missing click

Predict the log for a click at (80, 50), followed by one at (20, 50).
The first point misses the area. The second prints `count 1`. The
handler works, but the area only covers the first 40 units of the tile.

Replace the two size declarations inside `MouseArea` with
`anchors.fill: parent`. Both clicks now reach the handler. Starting
from zero, the log shows `count 1` followed by `count 2`.
