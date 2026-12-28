import assert from "node:assert/strict";
import { test } from "node:test";
import { best } from "./best.mts";

test("score any item and keep the first winner", () => {
    const first = { name: "Vega", altitude: 42 };
    const tied = { name: "Moon", altitude: 42 };
    const targets = Object.freeze([{ name: "M 31", altitude: 27 }, first, tied]);
    assert.equal(best(targets, item => item.altitude), first, "Keep the first object on a tie.");
    assert.equal(best(["M31", "Rigel"], name => name.length), "Rigel");
    assert.equal(best([-3, -2, -5], value => value), -2, "Compare negative scores too.");
    assert.equal(best([0], value => value), 0);
    assert.equal(best([], () => assert.fail("Nothing to score")), undefined);
});
