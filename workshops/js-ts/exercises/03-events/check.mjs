import assert from "node:assert/strict";
import { test } from "node:test";
import { setImmediate as next_turn } from "node:timers/promises";
import { capture } from "./events.mjs";

test("one camera takes each exposure in order", async () => {
    const log = [];
    const targets = ["Vega", "M 31", "Vega"];
    await capture(targets, async target => {
        log.push(`open ${target}`);
        await next_turn();
        log.push(`close ${target}`);
    });
    assert.equal(log.length, 6, "Wait for the last exposure before returning.");
    assert.deepEqual(log, [
        "open Vega", "close Vega",
        "open M 31", "close M 31",
        "open Vega", "close Vega",
    ], "Finish one exposure before starting the next.");
});

test("an empty session leaves the camera alone", async () => {
    let calls = 0;
    await capture([], async () => { calls += 1; });
    assert.equal(calls, 0);
});
