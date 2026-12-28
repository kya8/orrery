import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: dome }

    TestCase {
        name: "Roof"
        when: windowShown

        function test_cycle() {
            const window = findChild(dome, "window")
            const roof = findChild(dome, "roof")
            compare(roof.state, "")
            compare(roof.y, 0)

            mouseClick(window)
            compare(roof.state, "open", "Bind state to the requested position.")
            verify(roof.y > -roof.height, "Animate the roof instead of jumping to the end.")
            tryCompare(roof, "y", -roof.height, 1200, "Move up one full roof height.")

            dome.height = 320
            tryCompare(roof, "y", -roof.height, 1200, "Stay above the window after resizing.")
            mouseClick(window)
            compare(roof.state, "", "Return to the base state.")
            verify(roof.y < 0, "Animate the closing movement too.")
            tryCompare(roof, "y", 0, 1200, "Restore the original position.")
        }
    }
}
