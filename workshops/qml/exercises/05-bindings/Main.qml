import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: plan
    width: 640
    height: 420
    color: "#152233"

    readonly property int frames: frameSlider.value
    readonly property int seconds: timeSlider.value
    readonly property int budget: 240
    // TODO Derive total seconds from both controls.
    readonly property int duration: 60

    Column {
        anchors.centerIn: parent
        width: Math.min(444, parent.width - 64)
        spacing: 18

        Text {
            text: "05   /   EXPOSURE BUDGET"
            color: "#86e4e2"
            font.letterSpacing: 2
            font.pixelSize: 16
        }

        Text {
            text: plan.duration + " / " + plan.budget + " s"
            font.pixelSize: 42
            font.weight: Font.DemiBold
            color: plan.duration > plan.budget ? "#ffa37c" : "#f3f8fa"
        }

        Rectangle {
            width: parent.width
            height: 12
            radius: 6
            color: "#34516c"

            Rectangle {
                objectName: "fill"
                // TODO Track the fraction used, bounded by the whole bar.
                width: parent.width / 4
                height: parent.height
                radius: parent.radius
                color: plan.duration > plan.budget ? "#ffa37c" : "#86e4e2"
            }
        }

        Text {
            text: "Frames     " + plan.frames
            color: "#dbe8f2"
            font.pixelSize: 17
        }

        Slider {
            id: frameSlider
            objectName: "frames"
            width: parent.width
            from: 1
            to: 10
            stepSize: 1
            value: 3
            snapMode: Slider.SnapAlways
            palette.dark: "#86e4e2"
            palette.midlight: "#34516c"
        }

        Text {
            text: "Seconds per frame     " + plan.seconds
            color: "#dbe8f2"
            font.pixelSize: 17
        }

        Slider {
            id: timeSlider
            objectName: "seconds"
            width: parent.width
            from: 5
            to: 60
            stepSize: 5
            value: 20
            snapMode: Slider.SnapAlways
            palette.dark: "#86e4e2"
            palette.midlight: "#34516c"
        }
    }
}
