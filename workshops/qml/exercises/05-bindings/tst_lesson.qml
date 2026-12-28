import QtQuick
import QtTest

Item {
    width: 640
    height: 420
    Main { id: plan }

    TestCase {
        name: "Exposure"
        when: windowShown

        function test_budget() {
            const frames = findChild(plan, "frames")
            const seconds = findChild(plan, "seconds")
            const fill = findChild(plan, "fill")
            for (const [count, time, width] of [[5, 20, 640], [5, 35, 640],
                                                [8, 30, 456], [9, 40, 382], [1, 5, 480]]) {
                frames.value = count
                seconds.value = time
                plan.width = width
                compare(plan.duration, count * time,
                        "Recompute the duration whenever either slider changes.")
                const expected = fill.parent.width * Math.min(1, count * time / 240)
                fuzzyCompare(fill.width, expected, 0.01,
                             "Use the current track width and stop at 100%.")
            }
        }
    }
}
