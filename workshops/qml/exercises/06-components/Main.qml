import QtQuick

Rectangle {
    id: panel
    width: 640
    height: 420
    color: "#152233"

    property string mode: "Moon"

    Column {
        anchors.centerIn: parent
        spacing: 28

        Text {
            text: "06   /   CHOOSE A PRESET"
            color: "#86e4e2"
            font.letterSpacing: 2
            font.pixelSize: 16
        }

        Row {
            id: choices
            spacing: 12
            readonly property real cardWidth: Math.min(152, (panel.width - 72) / 3)

            ModeCard {
                id: moon
                width: choices.cardWidth
                title: "Moon"
                accent: "#c0d5e9"
                selected: panel.mode === title
                TapHandler { onTapped: panel.mode = moon.title }
            }

            ModeCard {
                id: planet
                width: choices.cardWidth
                title: "Planet"
                accent: "#ffbb81"
                selected: panel.mode === title
                TapHandler { onTapped: panel.mode = planet.title }
            }

            ModeCard {
                id: nebula
                width: choices.cardWidth
                title: "Nebula"
                accent: "#86e4e2"
                selected: panel.mode === title
                TapHandler { onTapped: panel.mode = nebula.title }
            }
        }

        Text {
            text: "Active preset    /    " + panel.mode
            color: "#dbe8f2"
            font.pixelSize: 17
        }
    }
}
