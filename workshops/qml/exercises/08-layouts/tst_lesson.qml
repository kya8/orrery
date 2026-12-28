import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: panel }

    TestCase {
        name: "Horizon"
        when: windowShown

        function test_layout() {
            const row = findChild(panel, "row")
            const sky = findChild(panel, "sky")
            const info = findChild(panel, "info")
            const details = findChild(panel, "details")
            for (const [width, height, show] of [[640, 420, true], [480, 350, true],
                                                 [480, 350, false], [610, 398, true]]) {
                panel.width = width
                panel.height = height
                details.checked = show
                verify(waitForPolish(panel.Window.window), "Wait for geometry to settle.")
                compare(info.visible, show)
                if (show) {
                    compare(info.width, 144, "Give the details card a preferred width of 144.")
                    compare(info.height, row.height, "Stretch the card vertically.")
                    compare(info.x, sky.width + row.spacing, "Leave one gap between the panels.")
                }
                compare(sky.width, row.width - (show ? 144 + row.spacing : 0),
                        "Fill the space left after the optional card and spacing.")
                compare(sky.height, row.height, "Stretch the sky vertically.")
            }
        }
    }
}
