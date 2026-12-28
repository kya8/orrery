import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: sky }

    TestCase {
        name: "Finder"
        when: windowShown

        function test_settings() {
            compare(sky.targetName, "Saturn", "Set the name on the root Rectangle.")
            compare(sky.diameter, 96, "Use 96 as the unscaled diameter.")
        }

        function test_tracking() {
            const finder = findChild(sky, "finder")
            const planet = findChild(sky, "planet")
            compare(planet.width, sky.diameter)
            for (const width of [640, 384]) {
                sky.width = width
                mouseClick(finder)
                compare(planet.width, sky.magnified ? sky.diameter * 1.5 : sky.diameter)
                compare(planet.x + planet.width / 2, finder.width / 2,
                        "Keep the planet horizontally centered during zoom and resize.")
                compare(planet.y + planet.height / 2, finder.height / 2,
                        "Keep the planet vertically centered too.")
            }
        }
    }
}
