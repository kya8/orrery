import QtQuick

Rectangle {
    id: panel
    width: 480
    height: 340
    color: "#102435"
    property int percent: 50

    Column {
        anchors.centerIn: parent
        spacing: 18
        Text {
            text: "CYAN INK   /   " + panel.percent + "%"
            color: "#ecfaff"
            font.pixelSize: 24
            font.bold: true
        }
        Rectangle {
            id: track
            objectName: "track"
            width: panel.width - 96
            height: 52
            radius: 8
            color: "#274557"
            Rectangle {
                objectName: "ink"
                width: track.width * panel.percent / 100
                height: track.height
                radius: 8
                color: "#33d9e9"
            }
        }
        Text {
            text: "Click to change the level"
            color: "#a3c2d4"
            font.pixelSize: 16
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: panel.percent = (panel.percent + 25) % 125
    }
}
