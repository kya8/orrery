import QtQuick
import QtTest

TestCase {
    name: "ExposureProperty"

    Component { id: scene; Main {} }

    function test_binding_refreshes() {
        const view = createTemporaryObject(scene, this)
        compare(view.totalSeconds, 120)
        view.camera.seconds = 30
        compare(view.totalSeconds, 240, "Notify QML after storing the new exposure.")
    }

    function test_limits_and_notifications() {
        const view = createTemporaryObject(scene, this)
        changed.target = view.camera
        changed.clear()
        view.camera.seconds = -2
        compare(view.camera.seconds, 1, "Clamp the incoming value to at least one second.")
        compare(changed.count, 1)
        view.camera.seconds = 0
        compare(changed.count, 1, "Two inputs clamped to one second represent the same state.")
        view.camera.seconds = 300
        compare(view.camera.seconds, 90, "The camera tops out at ninety seconds.")
        compare(changed.count, 2)
        view.camera.seconds = 90
        compare(changed.count, 2, "Writing the current value must be silent.")
    }

    SignalSpy { id: changed; signalName: "secondsChanged" }
}
