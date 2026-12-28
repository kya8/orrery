import assert from "node:assert/strict";
import { test } from "node:test";
import { exposure } from "./budget.mjs";

test("the clock keeps counting when the meter fills up", () => {
    for (const [frames, seconds] of [[3, 20], [6, 20], [6, 15], [1, 5], [8, 30]]) {
        const { duration, fill } = exposure(frames, seconds);
        assert.equal(duration, frames * seconds, "Recompute the duration for each exposure.");
        assert.equal(fill, duration / 240, "Express the meter reading as a fraction of 240.");
    }

    const { duration, fill } = exposure(9, 30);
    assert.equal(duration, 270, "Keep the full duration beyond the budget.");
    assert.equal(fill, 1, "Stop the meter at 100%.");
});
