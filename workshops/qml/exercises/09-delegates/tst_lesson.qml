import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: panel }

    TestCase {
        name: "Queue"
        when: windowShown

        function test_queue() {
            const view = findChild(panel, "queue")
            function checkRow(index, title, duration) {
                tryVerify(() => view.itemAtIndex(index) !== null, 1000, "Create a visible row.")
                const row = view.itemAtIndex(index)
                compare(findChild(row, "target").text, title, "Read targetName from the model.")
                compare(findChild(row, "time").text, duration + " min", "Format the minutes role.")
                mouseClick(row)
                compare(view.currentIndex, index, "Select the tapped item's current index.")
                compare(view.currentItem, row)
            }

            checkRow(1, "Saturn", 8)
            view.model.setProperty(1, "minutes", 17)
            checkRow(1, "Saturn", 17)
            view.model.insert(0, {targetName: "Pluto", minutes: 6})
            view.forceLayout()
            view.positionViewAtBeginning()
            checkRow(0, "Pluto", 6)
            checkRow(2, "Saturn", 17)
        }
    }
}
