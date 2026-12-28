import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: panel }

    SignalSpy {
        id: captures
        signalName: "captured"
    }

    TestCase {
        name: "Burst"
        when: windowShown

        function init() {
            panel.frames = 0
            captures.target = findChild(panel, "shutter")
            captures.clear()
        }

        function test_payload() {
            const burst = findChild(panel, "burst")
            verify(captures.valid, "Expose a captured(int count) signal.")
            burst.value = 5
            mouseClick(captures.target)
            compare(captures.count, 1, "Emit exactly once per tap.")
            compare(captures.signalArguments[0][0], 5, "Emit the current burst size.")
            burst.value = 2
            mouseClick(captures.target)
            compare(captures.count, 2)
            compare(captures.signalArguments[1][0], 2, "Use the new size after a change.")
            compare(panel.frames, 7, "Keep frames from earlier taps.")
        }

        function test_receiver() {
            captures.target.captured(8)
            captures.target.captured(4)
            compare(panel.frames, 12, "Add each count argument to the running total.")
        }
    }
}
