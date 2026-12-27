import QtQuick
import QtTest

Item {
    id: screen
    width: 640
    height: 420

    Component { id: scene; Main {} }
    SignalSpy { id: inserted; signalName: "rowsInserted" }

    TestCase {
        name: "TargetCatalog"
        when: windowShown

        function test_roles() {
            const view = createTemporaryObject(scene, screen)
            compare(view.list.count, 2)
            view.list.forceLayout()
            compare(view.list.itemAtIndex(0).targetName, "Andromeda")
            compare(view.list.itemAtIndex(0).seconds, 45, "Read the duration from the requested row.")
            compare(view.list.itemAtIndex(1).seconds, 15)
        }

        function test_insert() {
            const view = createTemporaryObject(scene, screen)
            inserted.target = view.catalog
            inserted.clear()
            view.catalog.add_target("  M 33  ", 28)
            compare(inserted.count, 1, "Bracket the insertion with beginInsertRows and endInsertRows.")
            compare(inserted.signalArguments[0][1], 2, "The first inserted row was the old row count.")
            compare(inserted.signalArguments[0][2], 2, "The final row number is inclusive.")
            compare(view.list.count, 3)
            view.list.forceLayout()
            compare(view.list.itemAtIndex(2).targetName, "M 33", "Trim leading and trailing whitespace.")
            compare(view.list.itemAtIndex(2).seconds, 28)
            view.catalog.add_target("Vega", 90)
            compare(view.list.count, 4)
        }

        function test_invalid_input() {
            const view = createTemporaryObject(scene, screen)
            inserted.target = view.catalog
            inserted.clear()
            view.catalog.add_target("    ", 10)
            view.catalog.add_target("Orion", 0)
            view.catalog.add_target("Orion", 91)
            compare(inserted.count, 0, "Never announce rejected changes.")
            compare(view.catalog.rowCount(), 2, "Validate duration and name in C++.")
        }
    }
}
