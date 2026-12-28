import QtQuick

Rectangle {
    id: dome
    width: 640
    height: 420
    color: "#152233"
    property bool opened: false

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 34
        text: "10   /   DOME CONTROL"
        color: "#86e4e2"
        font.letterSpacing: 2
        font.pixelSize: 16
    }

    Rectangle {
        id: window
        objectName: "window"
        anchors.centerIn: parent
        width: Math.min(420, parent.width - 64)
        height: Math.min(212, parent.height - 142)
        clip: true
        color: "#0c1727"

        Rectangle {
            anchors.centerIn: parent
            width: 110
            height: width
            radius: 55
            color: "#ffdb95"

            Rectangle {
                x: 22
                y: -10
                width: parent.width
                height: width
                radius: 55
                color: window.color
            }
        }

        Rectangle {
            id: roof
            objectName: "roof"
            width: parent.width
            height: parent.height
            y: 0
            color: "#28435c"

            Text {
                anchors.centerIn: parent
                text: "ROOF CLOSED"
                font.letterSpacing: 3
                font.pixelSize: 14
                color: "#dbe8f2"
            }

            state: dome.opened ? "open" : ""
            states: State {
                name: "open"
                PropertyChanges { roof.y: -roof.height }
            }
            transitions: Transition {
                NumberAnimation {
                    properties: "y"
                    duration: 360
                    easing.type: Easing.InOutCubic
                }
            }
        }

        TapHandler {
            onTapped: dome.opened = !dome.opened
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 34
        text: dome.opened ? "Tap to close" : "Tap the roof to open"
        color: "#dbe8f2"
        font.pixelSize: 17
    }
}
