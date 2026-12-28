import assert from "node:assert/strict";
import { test } from "node:test";
import { describe } from "./state.mts";

test("each station state shows its own payload", () => {
    assert.equal(describe({ kind: "idle" }), "Idle");
    for (const target of ["Deneb", "M 31"]) {
        assert.equal(describe({ kind: "tracking", target }), `Tracking ${target}`);
    }
    assert.equal(describe({ kind: "fault", code: 12 }), "Fault 12", "Include the fault code.");
    assert.equal(describe({ kind: "fault", code: 0 }), "Fault 0", "Keep fault code zero.");
});
