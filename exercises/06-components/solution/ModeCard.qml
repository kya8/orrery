import QtQuick

Rectangle {
    id: card
    required property string title
    required property color accent
    property bool selected: false

    implicitWidth: 152
    implicitHeight: 168
    radius: 16
    color: selected ? "#243c54" : "#102033"
    border.width: 2
    border.color: selected ? accent : "#34516c"

    Rectangle {
        objectName: "swatch"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 32
        width: 56
        height: 56
        radius: 28
        color: card.accent
    }

    Text {
        objectName: "caption"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 110
        text: card.title
        font.pixelSize: 18
        font.weight: Font.DemiBold
        color: "#f3f8fa"
    }
}
