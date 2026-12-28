import QtQuick

Window {
    id: consoleWindow
    width: 640
    height: 420
    minimumWidth: 350
    minimumHeight: 300
    visible: true
    color: "#152233"
    title: "03  /  Console"

    readonly property string station: "KEPLER 07"
    property bool online: true

    Column {
        anchors.centerIn: parent
        spacing: 24

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "STATION   /   03"
            color: "#86e4e2"
            font.pixelSize: 14
            font.letterSpacing: 3
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            objectName: "callSign"
            // TODO Use qmllint to find the implicit lookup. Qualify the name.
            text: station
            font.pixelSize: 42
            font.weight: Font.DemiBold
            color: "#eff6ff"
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 224
            height: 56
            radius: 28
            color: consoleWindow.online ? "#86e4e2" : "#ffbb81"

            Text {
                anchors.centerIn: parent
                objectName: "statusLabel"
                // TODO Give the tool enough information to resolve this name too.
                text: online ? "Online   ·   tap to pause" : "Paused   ·   tap to start"
                font.pixelSize: 16
                color: "#152233"
            }
            TapHandler {
                onTapped: consoleWindow.online = !consoleWindow.online
            }
        }
    }
}
