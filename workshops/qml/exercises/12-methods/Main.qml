import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Lab.Methods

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

    Planner { id: planner }
    property alias targetName: field.text
    property alias seconds: duration.value
    readonly property int frames: planner.frames_for(300, root.seconds)
    // TODO: Bind this to the label returned by the C++ planner.
    readonly property string caption: "Plan pending"

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 64, 460)
        spacing: 16

        Text {
            text: "12    /    FIVE MINUTE PLAN"
            color: "#86e4e2"
            font { pixelSize: 16; letterSpacing: 2 }
        }
        Text {
            text: root.caption
            textFormat: Text.PlainText
            Layout.fillWidth: true
            elide: Text.ElideMiddle
            color: "#f3f8fa"
            font { pixelSize: Math.min(38, root.width / 11); bold: true }
        }
        TextField {
            id: field
            Layout.fillWidth: true
            text: "Andromeda"
            placeholderText: "Target name"
            selectByMouse: true
        }
        RowLayout {
            Text {
                Layout.fillWidth: true
                text: "Seconds per frame"
                color: "#becfe4"
                font.pixelSize: 17
            }
            SpinBox {
                id: duration
                from: 1
                to: 300
                value: 20
                editable: true
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 14
            radius: 7
            color: "#32455f"
            Rectangle {
                width: parent.width * root.frames * root.seconds / 300
                height: parent.height
                radius: 7
                color: "#ffdb95"
            }
        }
        Text {
            text: root.frames + " frames   ·   " + (300 - root.frames * root.seconds) + " s unused"
            color: "#ffdb95"
            font.pixelSize: 17
        }
    }
}
