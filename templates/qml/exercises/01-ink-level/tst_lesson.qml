import QtQuick
import QtTest

Item {
    width: 640
    height: 360
    Main { id: panel }

    TestCase {
        name: "InkLevel"
        when: windowShown

        function test_binding() {
            const track = findChild(panel, "track")
            const ink = findChild(panel, "ink")
            compare(ink.width, track.width / 2, "Start with a half-full gauge.")
            mouseClick(panel)
            compare(ink.width, track.width * 0.75,
                    "Update the bar when the ink percentage changes.")
            panel.width = 536
            compare(ink.width, track.width * 0.75,
                    "Use the current track width after a resize.")
            for (const level of [100, 0, 37]) {
                panel.percent = level
                compare(ink.width, track.width * level / 100,
                        "Show the correct fraction at " + level + "%.")
            }
        }
    }
}
