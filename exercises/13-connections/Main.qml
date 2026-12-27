import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Lab.Connections

Rectangle {
    id: root
    width: 640
    height: 420
    color: "#152233"
    palette {
        button: "#86e4e2"
        buttonText: "#152233"
        mid: "#34516c"
        base: "#0c1727"
        text: "#f3f8fa"
        placeholderText: "#9caec6"
        highlight: "#86e4e2"
        highlightedText: "#152233"
    }

    property int count: 0
    property string status: "Ready"
    signal requested(string targetName)

    onRequested: function(targetName) {
        shutter.capture(targetName)
    }

    Shutter { id: shutter }
    Connections {
        target: shutter

        function onRejected(reason) {
            root.status = reason
        }

        function onCaptured(sequence, name) {
            // TODO: Update count and status from the two arguments.
            pulse.restart()
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 64, 460)
        spacing: 18

        Text {
            text: "13    /    REMOTE SHUTTER"
            color: "#86e4e2"
            font { pixelSize: 16; letterSpacing: 2 }
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 140
            implicitHeight: 140
            radius: 70
            border { width: 2; color: "#86e4e2" }
            color: "#22354a"

            Text {
                anchors.centerIn: parent
                text: root.count
                color: "#f3f8fa"
                font { pixelSize: 44; bold: true }
            }
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "#86e4e2"
                opacity: 0
                NumberAnimation on opacity {
                    id: pulse
                    running: false
                    from: 0.8
                    to: 0
                    duration: 360
                }
            }
        }
        Text {
            text: root.status
            textFormat: Text.PlainText
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            font.pixelSize: 20
            color: "#ffdb95"
        }
        RowLayout {
            TextField {
                id: field
                Layout.fillWidth: true
                text: "Orion"
                placeholderText: "Target name"
                onAccepted: root.requested(text)
            }
            Button {
                text: "Capture"
                onClicked: root.requested(field.text)
            }
        }
    }
}
