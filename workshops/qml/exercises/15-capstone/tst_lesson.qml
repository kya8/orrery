import QtQuick
import QtTest

Item {
    id: screen
    width: 640
    height: 420

    Component { id: scene; Main {} }

    SignalSpy { id: edited; signalName: "dataChanged" }
    SignalSpy { id: removed; signalName: "rowsRemoved" }
    SignalSpy { id: total; signalName: "framesLeftChanged" }
    SignalSpy { id: captured; signalName: "frameCaptured" }

    TestCase {
        name: "CaptureQueue"
        when: windowShown

        function test_step_and_finish() {
            const view = createTemporaryObject(scene, screen)
            const queue = view.queue
            queue.enqueue("M 31", 2)
            queue.enqueue("Orion", 1)
            compare(view.remaining, 3)
            view.list.forceLayout()

            for (const spy of [edited, removed, total, captured]) {
                spy.target = queue
                spy.clear()
            }

            queue.advance()
            compare(edited.count, 1, "Signal a role change while the first job still has frames.")
            compare(view.list.itemAtIndex(0).frames, 1, "Refresh the remaining dots in the delegate.")
            compare(removed.count, 0)
            compare(total.count, 1, "Notify the total after decrementing.")
            compare(view.remaining, 2)
            compare(captured.count, 1)
            compare(view.lastTarget, "M 31", "Remember the target in onFrameCaptured.")

            queue.advance()
            compare(removed.count, 1, "Remove a finished job using the model protocol.")
            compare(view.list.count, 1)
            compare(edited.count, 1, "There is no role update when a job leaves the queue.")
            compare(view.remaining, 1)
            compare(captured.signalArguments[1][0], "M 31", "Preserve the name before removing the first job.")

            queue.advance()
            compare(view.list.count, 0)
            compare(removed.count, 2)
            compare(view.remaining, 0)
            compare(view.lastTarget, "Orion")
            queue.advance()
            compare(total.count, 3, "Only emit when a frame was taken.")
            compare(captured.count, 3, "Advancing an empty queue must be a no-op.")
        }

        function test_automatic_capture() {
            const view = createTemporaryObject(scene, screen)
            compare(view.active, false)
            view.automatic = true
            compare(view.active, false, "An empty queue must stay idle.")
            view.queue.enqueue("Vega", 1)
            compare(view.active, true, "Start the timer when work arrives in automatic mode.")
            view.automatic = false
            compare(view.active, false, "Pause must stop the timer.")
            view.automatic = true
            tryCompare(view, "remaining", 0, 2400, "Bind the Timer to automatic mode and remaining work.")
            compare(view.lastTarget, "Vega")
            compare(view.active, false, "Stop after the last frame.")
        }
    }
}
