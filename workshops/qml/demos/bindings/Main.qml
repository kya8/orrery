import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    id: root

    required property Gain gain
    property bool frozen: false

    width: 720
    height: 470
    minimumWidth: 610
    minimumHeight: 435
    visible: true
    title: "Binding bench"
    color: "#152233"

    component Action: Button {
        id: action

        font.pixelSize: 15
        font.weight: Font.DemiBold
        palette.buttonText: enabled ? "#152233" : "#9ab2cd"
        background: Rectangle {
            implicitWidth: 108
            implicitHeight: 42
            radius: 8
            color: action.enabled ? "#ffe3a0" : "#21364c"
            opacity: action.down ? 0.75 : 1
            border.color: action.visualFocus ? "white" : "transparent"
            border.width: 2
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 18

        Column {
            spacing: 6
            Text {
                text: "Binding bench"
                color: "#f3f9ff"
                font.pixelSize: 30
                font.weight: Font.DemiBold
            }
            Text {
                text: "Move the slider. Freeze B, then move the slider again."
                color: "#bad0e4"
                font.pixelSize: 16
            }
        }

        RowLayout {
            spacing: 18
            Text {
                text: "Gain"
                color: "#f3f9ff"
                font.pixelSize: 17
            }

            Slider {
                Layout.fillWidth: true
                Accessible.name: "Gain"
                to: 100
                stepSize: 1
                value: root.gain.value
                onMoved: root.gain.value = value
                palette.window: "#edffff"
                palette.midlight: "#344963"
                palette.dark: "#78e3df"
            }
        }

        RowLayout {
            spacing: 16
            uniformCellSizes: true

            Meter {
                Layout.fillWidth: true
                Layout.fillHeight: true
                label: "A   /   LIVE"
                accent: "#78e3df"
                reading: root.gain.value
            }

            Meter {
                id: output

                Layout.fillWidth: true
                Layout.fillHeight: true
                label: root.frozen ? "B   /   FROZEN" : "B   /   LIVE"
                accent: "#ffe3a0"
                reading: root.gain.value
            }
        }

        RowLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                text: root.frozen ? "B holds a copy of the value." : "B follows changes to gain.value."
                color: "#bad0e4"
                font.pixelSize: 16
            }

            Action {
                text: "Freeze B"
                enabled: !root.frozen
                onClicked: {
                    output.reading = root.gain.value
                    root.frozen = true
                }
            }

            Action {
                text: "Rebind B"
                enabled: root.frozen
                onClicked: {
                    output.reading = Qt.binding(() => root.gain.value)
                    root.frozen = false
                }
            }
        }
    }
}
