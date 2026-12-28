pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    width: 820
    height: 600
    minimumWidth: 640
    minimumHeight: 500
    visible: true
    color: "#152233"
    title: "Lunar Observatory"

    Moon {
        id: moon
    }

    Timer {
        interval: 40
        repeat: true
        running: play.checked
        onTriggered: moon.advance(0.04)
    }

    component Caption: Text {
        color: "#93dede"
        font.pixelSize: 12
        font.weight: Font.DemiBold
        font.letterSpacing: 1.6
    }

    component Action: Button {
        id: action

        font.pixelSize: 15
        font.weight: Font.DemiBold
        palette.buttonText: "#ecf4fb"
        palette.brightText: "#102234"
        background: Rectangle {
            implicitHeight: 46
            radius: 9
            color: action.highlighted ? "#78e3df" : action.hovered ? "#304560" : "#21334a"
            opacity: action.down ? 0.75 : 1
            border.color: action.visualFocus ? "#ffe3a0" : "transparent"
            border.width: 2
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Horizon {
            id: sky

            Layout.fillWidth: true
            Layout.fillHeight: true

            MoonFace {
                anchors.centerIn: parent
                width: Math.min(sky.height * 0.42, sky.width * 0.32)
                height: width
                illumination: moon.illumination
                waxing: moon.day <= moon.period / 2
            }

            RowLayout {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 28

                Column {
                    Layout.fillWidth: true
                    spacing: 6
                    Caption { text: "LUNAR OBSERVATORY" }
                    Text {
                        text: moon.phase
                        color: "#eff7ff"
                        font.pixelSize: 28
                        font.weight: Font.DemiBold
                    }
                }

                Column {
                    spacing: 6
                    Caption { text: "ILLUMINATED" }
                    Text {
                        anchors.right: parent.right
                        text: Math.round(moon.illumination * 100) + "%"
                        color: "#ffe3a0"
                        font.pixelSize: 28
                        font.weight: Font.DemiBold
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 24
            spacing: 18

            RowLayout {
                spacing: 16

                Action {
                    id: play

                    Layout.preferredWidth: 96
                    checkable: true
                    highlighted: true
                    text: checked ? "Pause" : "Play"
                }

                Slider {
                    Layout.fillWidth: true
                    Accessible.name: "Day of lunar cycle"
                    to: moon.period
                    value: moon.day
                    palette.window: "#edffff"
                    palette.midlight: "#344963"
                    palette.dark: "#78e3df"
                    onMoved: {
                        play.checked = false
                        moon.day = value
                    }
                }

                Text {
                    Layout.preferredWidth: 118
                    horizontalAlignment: Text.AlignRight
                    text: "Day " + moon.day.toFixed(1) + " / " + moon.period.toFixed(1)
                    color: "#ecf4fb"
                    font.pixelSize: 16
                    font.weight: Font.Medium
                }
            }

            RowLayout {
                spacing: 10
                uniformCellSizes: true

                Repeater {
                    model: ["New moon", "First quarter", "Full moon", "Last quarter"]

                    delegate: Action {
                        id: preset

                        required property int index
                        required property string modelData
                        Layout.fillWidth: true
                        text: modelData
                        onClicked: {
                            play.checked = false
                            moon.day = moon.period * index / 4
                        }

                        contentItem: Item {
                            Row {
                                anchors.centerIn: parent
                                spacing: 9

                                MoonFace {
                                    width: 20
                                    height: 20
                                    illumination: [0, 0.5, 1, 0.5][preset.index]
                                    waxing: preset.index === 1
                                }

                                Text {
                                    text: preset.text
                                    color: preset.palette.buttonText
                                    font: preset.font
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
