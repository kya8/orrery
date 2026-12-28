import assert from "node:assert/strict";
import { test } from "node:test";
import { read_plan } from "./plan.mts";

test("the runtime checks both fields of an incoming plan", () => {
    const valid = { frames: 3, seconds: 20 };
    assert.deepEqual(read_plan(valid), valid, "Accept a valid exposure plan.");
    for (const input of [null, undefined, [], {}, true, "plan", { frames: 3 }, { seconds: 20 }]) {
        assert.equal(read_plan(input), undefined, "Reject invalid input at runtime.");
    }
    for (const value of ["20", true, 0, -1, 1.5, NaN, Infinity, Number.MAX_SAFE_INTEGER + 1]) {
        for (const field of ["frames", "seconds"]) {
            const plan = { ...valid, [field]: value };
            assert.equal(read_plan(plan), undefined, `Require a positive safe integer for ${field}.`);
        }
    }
    assert.deepEqual(read_plan({ frames: 1, seconds: 1, camera: "west" }),
        { frames: 1, seconds: 1 }, "Return only the two exposure fields.");
});
