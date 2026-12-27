pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: meter

    required property string label
    required property color accent
    required property int reading

    radius: 14
    color: "#20354c"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 8

        Text {
            text: meter.label
            color: meter.accent
            font.pixelSize: 14
            font.weight: Font.DemiBold
            font.letterSpacing: 1.5
        }

        Text {
            Layout.fillHeight: true
            verticalAlignment: Text.AlignVCenter
            text: meter.reading + "%"
            color: "#f3f9ff"
            font.pixelSize: 52
            font.weight: Font.Medium
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 28
            color: "#38526a"

            Rectangle {
                height: parent.height
                width: parent.width * meter.reading / 100
                color: meter.accent
            }

            Repeater {
                model: 19
                Rectangle {
                    required property int index
                    width: 4
                    height: parent.height
                    x: parent.width * (index + 1) / 20 - width / 2
                    color: meter.color
                }
            }
        }
    }
}
