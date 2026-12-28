import QtQuick

Rectangle {
    id: sky
    width: 640
    height: 420
    color: "#152233"

    // TODO Set the target to Saturn and its normal diameter to 96 pixels.
    property string targetName: "Unknown"
    property int diameter: 64
    property bool magnified: false

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 34
        text: "04   /   FINDER     •     " + sky.targetName
        color: "#86e4e2"
        font.letterSpacing: 2
        font.pixelSize: 17
    }

    Rectangle {
        id: finder
        objectName: "finder"
        anchors.centerIn: parent
        width: Math.min(480, parent.width - 48)
        height: Math.min(228, parent.height - 136)
        color: "#0c1727"
        radius: 18

        Rectangle {
            anchors.centerIn: parent
            width: 186
            height: width
            radius: width / 2
            color: "transparent"
            border.color: "#365572"
        }

        Rectangle {
            objectName: "planet"
            // TODO Replace these two lines with one anchor that centers both axes.
            x: 32
            anchors.verticalCenter: parent.verticalCenter
            width: sky.diameter * (sky.magnified ? 1.5 : 1)
            height: width
            radius: width / 2
            color: "#ffbb81"

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 1.65
                height: 9
                radius: 5
                rotation: -17
                color: "#ffebba"
            }
        }

        TapHandler {
            onTapped: sky.magnified = !sky.magnified
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 36
        text: sky.magnified ? "Tap to zoom out" : "Tap the finder to zoom in"
        font.pixelSize: 16
        color: "#dbe8f2"
    }
}
