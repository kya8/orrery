pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Lab.Capstone

Rectangle {
    id: root
    width: 640
    height: 420
    color: "#152233"
    palette {
        button: "#86e4e2"
        buttonText: "#152233"
        mid: "#34516c"
        base: "#0c1727"
        text: "#f3f8fa"
        placeholderText: "#9caec6"
        highlight: "#86e4e2"
        highlightedText: "#152233"
        dark: "#ffdb95"
        brightText: "#152233"
    }

    property string lastTarget: ""
    property alias automatic: autoButton.checked
    readonly property alias queue: jobs
    readonly property alias list: jobView
    readonly property alias active: cadence.running
    readonly property int remaining: jobs.framesLeft

    CaptureQueue { id: jobs }

    Connections {
        target: jobs

        function onFrameCaptured(name) {
            // TODO: Remember the captured target.
        }
    }

    Timer {
        id: cadence
        interval: 750
        repeat: true
        // TODO: Run while automatic mode is selected and work remains.
        running: false
        onTriggered: jobs.advance()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(28, root.width / 20)
        spacing: 15

        RowLayout {
            Text {
                Layout.fillWidth: true
                text: "15    /    CAPTURE QUEUE"
                color: "#86e4e2"
                font { pixelSize: 16; letterSpacing: 2 }
            }
            Text {
                text: (root.active && root.width > 460 ? "Auto   ·   " : "") + root.remaining + " left"
                color: "#ffdb95"
                font { pixelSize: 23; bold: true }
            }
        }
        RowLayout {
            TextField {
                id: targetField
                Layout.fillWidth: true
                text: "Andromeda"
                placeholderText: "Target name"
            }
            SpinBox {
                id: batchSize
                Layout.preferredWidth: 120
                from: 1
                to: 9
                value: 3
            }
            Button {
                text: root.width > 460 ? "Add frames" : "Add"
                Layout.preferredWidth: root.width > 460 ? 100 : 68
                opacity: enabled ? 1 : 0.4
                enabled: targetField.text.trim().length > 0
                onClicked: {
                    jobs.enqueue(targetField.text, batchSize.value)
                    targetField.clear()
                    targetField.forceActiveFocus()
                }
            }
        }
        ListView {
            id: jobView
            Layout.fillHeight: true
            Layout.fillWidth: true
            clip: true
            spacing: 6
            model: jobs
            ScrollBar.vertical: ScrollBar {}

            Text {
                anchors.centerIn: parent
                visible: jobView.count === 0
                color: "#becfe4"
                font.pixelSize: 17
                text: root.lastTarget ? "Queue complete" : "Add a target to begin"
            }

            delegate: Rectangle {
                id: job
                required property string targetName
                required property int frames
                required property int index

                width: ListView.view.width
                height: 48
                radius: 8
                color: index === 0 ? "#205052" : "#24364c"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16

                    Text {
                        text: job.targetName
                        textFormat: Text.PlainText
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 17
                        color: "#f3f8fa"
                    }
                    Repeater {
                        model: job.frames
                        Rectangle {
                            implicitWidth: 10
                            implicitHeight: 10
                            radius: 5
                            color: job.index === 0 ? "#86e4e2" : "#9caec6"
                        }
                    }
                }
            }

            displaced: Transition {
                NumberAnimation { property: "y"; duration: 160 }
            }
        }
        RowLayout {
            Text {
                text: root.lastTarget ? "Last  ·  " + root.lastTarget : "Awaiting first frame"
                textFormat: Text.PlainText
                Layout.fillWidth: true
                elide: Text.ElideRight
                color: "#becfe4"
                font.pixelSize: 16
            }
            Button {
                Layout.preferredWidth: 75
                text: "Step"
                opacity: enabled ? 1 : 0.4
                enabled: root.remaining > 0 && !root.automatic
                onClicked: jobs.advance()
            }
            Button {
                id: autoButton
                Layout.preferredWidth: 75
                checkable: true
                text: checked ? "Pause" : "Auto"
            }
        }
    }
}
