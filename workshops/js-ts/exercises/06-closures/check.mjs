import assert from "node:assert/strict";
import { test } from "node:test";
import { make_log } from "./log.mjs";

test("each log numbers its own entries from one", () => {
    const east = make_log("East");
    const first = east("Deneb");
    assert.deepEqual(first, { station: "East", target: "Deneb", serial: 1 });
    assert.equal(east("Vega").serial, 2, "Advance the serial on every call.");

    const west = make_log("West");
    assert.equal(west("Rigel").serial, 1, "Give each new log its own counter.");
    assert.deepEqual(east("Vega"), { station: "East", target: "Vega", serial: 3 });
    assert.equal(make_log("East")("Deneb").serial, 1, "Even a reused name starts a fresh log.");
    assert.equal(first.serial, 1, "Keep earlier entries intact.");
});
