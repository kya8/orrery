import QtQuick
import QtTest
import Lab.Connections

TestCase {
    name: "ShutterEvents"

    Shutter { id: shutter }
    SignalSpy { id: accepted; target: shutter; signalName: "captured" }
    SignalSpy { id: refused; target: shutter; signalName: "rejected" }
    Main { id: view }

    function test_event_arguments() {
        shutter.capture("  Orion  ")
        compare(accepted.count, 1, "Publish one captured signal for a valid target.")
        compare(accepted.signalArguments[0][0], 1, "Start at one.")
        compare(accepted.signalArguments[0][1], "Orion", "Send the trimmed name.")
        shutter.capture("   ")
        compare(refused.count, 1)
        compare(accepted.count, 1, "A rejection must not publish a frame.")
        shutter.capture("M 31")
        compare(accepted.count, 2)
        compare(accepted.signalArguments[1][0], 2, "A rejection must not consume a number.")
        compare(accepted.signalArguments[1][1], "M 31")
    }

    function test_round_trip() {
        view.requested("M 81")
        compare(view.count, 1, "Receive the sequence in the Connections handler.")
        compare(view.status, "M 81", "Display the name supplied by the C++ signal.")
        view.requested("")
        compare(view.status, "Choose a target")
        compare(view.count, 1)
        view.requested("  M 82 ")
        compare(view.status, "M 82")
        compare(view.count, 2)
    }
}
