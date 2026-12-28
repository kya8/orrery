import assert from "node:assert/strict";
import { test } from "node:test";
import { log_entry } from "./observation.mts";

test("whole minutes", () => {
    assert.equal(log_entry({ target: "Moon", frames: 6, seconds: 20 }), "Moon · 2m 0s");
});

test("leftover seconds", () => {
    assert.equal(log_entry({ target: "M 31", frames: 3, seconds: 25 }), "M 31 · 1m 15s");
});
