import assert from "node:assert/strict";
import { test } from "node:test";
import { trace } from "./camera/trace.mjs";

test("the camera log shows the effect of awaiting the frame", async () => {
    assert.deepEqual(await trace(false), ["open", "reported", "close"]);
    assert.deepEqual(await trace(true), ["open", "close", "reported"]);
});
