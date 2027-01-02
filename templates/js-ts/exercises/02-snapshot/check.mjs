import assert from "node:assert/strict";
import { test } from "node:test";
import { readings } from "./station.mjs";

test("only the live display follows the station update", () => {
    const { live, morning } = readings();
    assert.equal(live.degrees, 9);
    assert.equal(morning.degrees, 6);
});
