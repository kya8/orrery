import assert from "node:assert/strict";
import { test } from "node:test";
import { label } from "./label.mts";

test("field notes and catalog records use the same label", () => {
    assert.equal(label({ name: "Moon", altitude: 0 }), "Moon · 0°");
    assert.equal(label({ name: "Vega", altitude: 58, magnitude: 0.03 }), "Vega · 58°");
    assert.equal(label({ name: "Sun", altitude: -12.5, source: "log" }), "Sun · -12.5°");
});
