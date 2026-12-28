import QtQuick

Rectangle {
    id: card
    // TODO Make the two inputs mandatory for every instance.
    property string title: "Mode"
    property color accent: "#ffffff"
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
        // TODO Use this instance's accent.
        color: "#567087"
    }

    Text {
        objectName: "caption"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 110
        // TODO Show the supplied title.
        text: "Mode"
        font.pixelSize: 18
        font.weight: Font.DemiBold
        color: "#f3f8fa"
    }
}
