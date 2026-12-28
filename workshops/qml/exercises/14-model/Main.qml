import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Lab.Model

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

    TargetModel { id: targets }
    readonly property alias catalog: targets
    readonly property alias list: catalogView

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(32, root.width / 20)
        spacing: 18

        Text {
            text: "14    /    TARGET CATALOG"
            color: "#86e4e2"
            font { pixelSize: 16; letterSpacing: 2 }
        }
        ListView {
            id: catalogView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: targets
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                id: row
                required property string targetName
                required property int seconds
                width: ListView.view.width
                height: 56
                radius: 8
                color: "#24364c"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18

                    Text {
                        Layout.fillWidth: true
                        text: row.targetName
                        textFormat: Text.PlainText
                        color: "#f3f8fa"
                        font.pixelSize: 18
                        elide: Text.ElideRight
                    }
                    Text {
                        text: row.seconds + " s"
                        color: "#ffdb95"
                        font { pixelSize: 18; bold: true }
                    }
                }
            }
        }
        RowLayout {
            TextField {
                id: field
                Layout.fillWidth: true
                text: "Pleiades"
                placeholderText: "Target name"
            }
            SpinBox {
                id: duration
                Layout.preferredWidth: 120
                from: 1
                to: 90
                value: 30
                editable: true
            }
            Text { text: "s"; color: "#becfe4" }
            Button {
                text: "Add"
                Layout.preferredWidth: 68
                opacity: enabled ? 1 : 0.4
                enabled: field.text.trim().length > 0
                onClicked: {
                    targets.add_target(field.text, duration.value)
                    field.clear()
                    catalogView.positionViewAtEnd()
                }
            }
        }
    }
}
