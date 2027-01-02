import QtQuick
import QtTest

Item {
    width: 480
    height: 340
    Main { id: panel }

    TestCase {
        name: "TapOrder"
        when: windowShown

        function test_ticket() {
            compare(panel.ticket, 40)
            for (const initial of [40, 41]) {
                mouseClick(panel)
                compare(panel.before, initial)
                compare(panel.after, initial + 1)
                compare(panel.ticket, panel.after)
            }
        }
    }
}
