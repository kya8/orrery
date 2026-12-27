import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: panel
    width: 640
    height: 420
    color: "#152233"
    property int frames: 0

    Column {
        anchors.centerIn: parent
        width: Math.min(388, parent.width - 64)
        spacing: 22

        Text {
            text: "07   /   BURST CAPTURE"
            color: "#86e4e2"
            font.letterSpacing: 2
            font.pixelSize: 16
        }

        Text {
            text: panel.frames + (panel.frames === 1 ? " frame saved" : " frames saved")
            color: "#f3f8fa"
            font.pixelSize: 32
            font.weight: Font.DemiBold
        }

        Slider {
            id: burst
            objectName: "burst"
            width: parent.width
            from: 1
            to: 8
            stepSize: 1
            value: 3
            snapMode: Slider.SnapAlways
            palette.dark: "#86e4e2"
            palette.midlight: "#34516c"
        }

        Shutter {
            objectName: "shutter"
            burstSize: burst.value
            // TODO Add the signal payload to the running total.
            onCaptured: function(count) {
                panel.frames = count
            }
        }
    }
}
