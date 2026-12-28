import assert from "node:assert/strict";
import { test } from "node:test";
import { shift } from "./shift.mts";

const jobs = Object.freeze([
    Object.freeze({ target: "Vega", frames: 2, seconds: 20 }),
    Object.freeze({ target: "M 31", frames: 1, seconds: 10 }),
]);

test("one camera, three frames and exactly enough time", async () => {
    const log = [];
    const report = await shift(jobs, 50, async (name, seconds) => {
        log.push([name, seconds]);
        await Promise.resolve();
        log.push("closed");
    });
    assert.deepEqual(log, [
        ["Vega", 20], "closed", ["Vega", 20], "closed", ["M 31", 10], "closed",
    ], "Await every frame in queue order, including an exact fit.");
    assert.deepEqual(report, { kind: "done", elapsed: 50 });
});

test("pause within a job even if a later frame would fit", async () => {
    const log = [];
    const report = await shift(jobs, 30, async name => { log.push(name); });
    assert.deepEqual(log, ["Vega"], "Stop before starting a frame that would exceed the budget.");
    assert.deepEqual(report, { kind: "paused", elapsed: 20, next: "Vega" });
});

test("an empty list and a zero budget are different", async () => {
    const unexpected = async () => assert.fail("Leave the camera idle.");
    assert.deepEqual(await shift([], 0, unexpected), { kind: "done", elapsed: 0 });
    assert.deepEqual(await shift(jobs, 0, unexpected), { kind: "paused", elapsed: 0, next: "Vega" });
});

test("a camera fault aborts the shift", async () => {
    const fault = new Error("Cloud cover");
    let calls = 0;
    await assert.rejects(shift(jobs, 90, async () => { ++calls; throw fault; }), fault);
    assert.equal(calls, 1, "Propagate the first fault without retrying.");
});
