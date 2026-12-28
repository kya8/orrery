pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: panel
    width: 640
    height: 420
    color: "#152233"

    ListModel {
        id: itinerary
        ListElement { targetName: "Moon"; minutes: 12 }
        ListElement { targetName: "Saturn"; minutes: 8 }
        ListElement { targetName: "Ring Nebula"; minutes: 30 }
        ListElement { targetName: "Mizar"; minutes: 5 }
        ListElement { targetName: "Andromeda"; minutes: 45 }
    }

    Text {
        x: 32
        y: 34
        text: "09   /   OBSERVING QUEUE"
        color: "#86e4e2"
        font.letterSpacing: 2
        font.pixelSize: 16
    }

    ListView {
        id: queue
        objectName: "queue"
        x: 32
        y: 82
        width: parent.width - 64
        height: parent.height - y - 32
        clip: true
        spacing: 10
        model: itinerary
        currentIndex: 0

        delegate: Rectangle {
            id: row
            // TODO Request the targetName and minutes roles, plus the view index.
            width: queue.width
            height: 52
            radius: 12
            color: ListView.isCurrentItem ? "#28546a" : "#0c1727"

            Text {
                objectName: "target"
                anchors.verticalCenter: parent.verticalCenter
                x: 20
                // TODO Show the target for this row.
                text: "Untitled"
                font.pixelSize: 18
                color: "#f3f8fa"
            }

            Text {
                objectName: "time"
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                anchors.rightMargin: 20
                // TODO Format the duration, e.g. "8 min".
                text: "0 min"
                font.pixelSize: 16
                color: "#86e4e2"
            }

            TapHandler {
                // TODO Select the tapped row.
                onTapped: queue.currentIndex = 0
            }
        }
    }
}
