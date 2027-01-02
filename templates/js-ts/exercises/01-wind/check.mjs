import assert from "node:assert/strict";
import { test } from "node:test";
import { wind_speed } from "./wind.mts";

test("the display distinguishes a silent sensor from calm air", () => {
    for (const previous of [12, 3.5, 0]) {
        assert.equal(wind_speed(null, previous), previous, "Use the previous speed when the sensor sends null.");
        assert.equal(wind_speed(0, previous), 0, "Keep zero when the sensor reports calm air.");
        assert.equal(wind_speed(8.5, previous), 8.5, "Show the new speed when a measurement arrives.");
    }
});
