import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: panel
    width: 640
    height: 420
    color: "#152233"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 18

        Text {
            text: "08   /   HORIZON"
            color: "#86e4e2"
            font.letterSpacing: 2
            font.pixelSize: 16
        }

        RowLayout {
            objectName: "row"
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Rectangle {
                objectName: "sky"
                // TODO Let this panel take all remaining width and height.
                implicitWidth: 156
                implicitHeight: 140
                radius: 14
                color: "#0c1727"

                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.height, parent.width) * 0.52
                    height: width
                    radius: width / 2
                    color: "#ffbb81"
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width - 32
                    height: 2
                    color: "#86e4e2"
                }
            }

            Rectangle {
                objectName: "info"
                // TODO Request 144 pixels horizontally and fill vertically.
                implicitWidth: 104
                implicitHeight: 140
                visible: details.checked
                color: "#243c54"
                radius: 14

                Column {
                    anchors.centerIn: parent
                    spacing: 8
                    Text {
                        text: "SUNSET"
                        font.pixelSize: 13
                        font.letterSpacing: 1
                        color: "#ffbb81"
                    }
                    Text {
                        text: "18:42"
                        font.pixelSize: 26
                        color: "#f3f8fa"
                    }
                }
            }
        }

        Switch {
            id: details
            objectName: "details"
            text: "Show details"
            checked: true
            font.pixelSize: 16
            palette.windowText: "#dbe8f2"
            palette.dark: "#86e4e2"
            palette.midlight: "#34516c"
        }
    }
}
