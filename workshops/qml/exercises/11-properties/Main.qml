import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Lab.Properties

Rectangle {
    id: root
    width: 640
    height: 420
    color: "#152233"
    palette {
        button: "#86e4e2"
        buttonText: "#152233"
        mid: "#34516c"
    }

    Exposure { id: exposure }
    readonly property alias camera: exposure
    readonly property int totalSeconds: exposure.seconds * 8

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 460)
        spacing: 18

        Text {
            text: "11    /    EXPOSURE TIME"
            color: "#86e4e2"
            font { pixelSize: 16; letterSpacing: 2 }
        }
        Text {
            text: exposure.seconds + " s"
            color: "#f3f8fa"
            font { pixelSize: 68; bold: true }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 12
            radius: 6
            color: "#32455f"

            Rectangle {
                width: parent.width * exposure.seconds / 90
                height: parent.height
                radius: 6
                color: "#86e4e2"
            }
        }
        Text {
            text: "Eight frames  ·  " + root.totalSeconds + " seconds of light"
            color: "#becfe4"
            font.pixelSize: 17
        }
        RowLayout {
            spacing: 8
            Button {
                text: "− 5 s"
                onClicked: exposure.seconds -= 5
            }
            Button {
                text: "+ 5 s"
                onClicked: exposure.seconds += 5
            }
            Button {
                palette.button: "#becfe4"
                text: "Reset"
                onClicked: exposure.seconds = 15
            }
        }
    }
}
