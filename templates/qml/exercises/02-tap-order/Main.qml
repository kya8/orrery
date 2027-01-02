import QtQuick

Rectangle {
    id: panel
    width: 480
    height: 340
    color: "#102435"
    property int ticket: 40
    property int before: 0
    property int after: 0

    signal stamp()
    onStamp: panel.ticket += 1

    Column {
        anchors.centerIn: parent
        spacing: 18
        Text {
            text: "TICKET   /   " + panel.ticket
            color: "#ecfaff"
            font.pixelSize: 24
            font.bold: true
        }
        Text {
            text: "Before   " + (panel.before || "–") + "      After   " + (panel.after || "–")
            color: "#33d9e9"
            font.pixelSize: 21
        }
        Text {
            text: "Click to stamp a ticket"
            color: "#a3c2d4"
            font.pixelSize: 16
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: {
            panel.before = panel.ticket
            panel.stamp()
            panel.after = panel.ticket
        }
    }
}
