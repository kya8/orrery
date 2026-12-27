import QtQuick
import QtTest
import Lab.Methods

TestCase {
    name: "FrameBudget"
    Planner { id: planner }
    Main { id: view }

    function test_whole_frames() {
        compare(planner.frames_for(180, 30), 6, "Return whole exposures for arbitrary budgets.")
        compare(planner.frames_for(119, 40), 2, "A partial frame does not fit.")
        compare(planner.frames_for(1, 60), 0)
        compare(planner.frames_for(0, 10), 0)
        compare(planner.frames_for(-20, 5), 0)
        compare(planner.frames_for(100, 0), 0)
        compare(planner.frames_for(100, -5), 0)
    }

    function test_method_is_visible() {
        compare(typeof planner.label, "function", "Expose Planner::label to QML.")
        compare(planner.label("  Véga  ", 7), "Véga × 7")
        compare(planner.label("  ", 0), "Untitled × 0")
    }

    function test_reactive_caption() {
        view.targetName = "  M 42  "
        view.seconds = 35
        compare(view.caption, "M 42 × 8", "Bind caption to both the target name and frame count.")
        view.seconds = 100
        compare(view.caption, "M 42 × 3")
        view.targetName = "M 31"
        compare(view.caption, "M 31 × 3")
    }
}
