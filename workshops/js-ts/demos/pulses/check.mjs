import assert from "node:assert/strict";
import { test } from "node:test";
import { observe } from "./pulses.mjs";

test("the queued microtask runs between resumptions", async () => {
    const log = [];
    const finished = observe((source, event) => log.push(event));
    assert.deepEqual(log, [
        "Request exposure", "Open the shutter", "Continue at the console",
    ]);
    await finished;
    assert.deepEqual(log.slice(3), [
        "First pulse", "Read the guide star", "Second pulse",
        "Store the frame", "Report the result",
    ]);
});
