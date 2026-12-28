import assert from "node:assert/strict";
import { test } from "node:test";
import { queue_visible } from "./targets.mjs";

test("visible targets become independent queue entries in catalog order", () => {
    const catalog = [
        { name: "Rigel", altitude: 30, frames: 4, filter: "red" },
        { name: "M 31", altitude: 29, frames: 3 },
        { name: "Vega", altitude: 62, frames: 1 },
    ];
    const original = structuredClone(catalog);
    const queue = queue_visible(catalog);
    assert.deepEqual(queue, [original[0], original[2]], "Queue only targets at or above 30 degrees.");
    assert.deepEqual(catalog, original, "Leave the catalog intact.");

    queue[0].frames += 1;
    catalog[2].altitude = 28;
    assert.equal(catalog[0].frames, 4, "Give each queued target its own object.");
    assert.equal(queue[1].altitude, 62, "Keep the queued altitude even if the catalog changes.");
});

test("an empty catalog gives a fresh empty queue", () => {
    const catalog = [];
    const queue = queue_visible(catalog);
    assert.deepEqual(queue, []);
    assert.notEqual(queue, catalog, "Return a new array even when the catalog is empty.");
});
