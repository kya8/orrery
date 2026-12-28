import QtQuick

Rectangle {
    id: shutter
    required property int burstSize
    signal captured(int count)

    implicitWidth: 190
    implicitHeight: 58
    color: tap.pressed ? "#5acac7" : "#86e4e2"
    radius: height / 2

    Text {
        anchors.centerIn: parent
        text: "Capture  × " + shutter.burstSize
        font.pixelSize: 18
        font.weight: Font.DemiBold
        color: "#102033"
    }

    TapHandler {
        id: tap
        // TODO Emit captured with the requested burst size.
        onTapped: shutter.captured(1)
    }
}
