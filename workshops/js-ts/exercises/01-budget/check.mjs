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

test("the same rule works across exposure plans", () => {
    const seed = 240;
    let state = seed;
    function sample(limit) {
        state = (Math.imul(state, 1664525) + 1013904223) >>> 0;
        return 1 + Math.floor(state / 2 ** 32 * limit);
    }

    for (let i = 0; i < 32; ++i) {
        const frames = sample(12);
        const seconds = sample(60);
        const plan = `${frames} frames at ${seconds} seconds (seed ${seed})`;
        const { duration, fill } = exposure(frames, seconds);
        const total = frames * seconds;
        assert.equal(duration, total, `Check the full duration for ${plan}.`);
        assert.equal(fill, Math.min(total / 240, 1), `Check the meter for ${plan}.`);
    }
});
