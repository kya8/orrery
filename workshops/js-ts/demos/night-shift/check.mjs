import assert from "node:assert/strict";
import { test } from "node:test";
import Session from "./session.js";

test("only the meter caps at the budget", () => {
    const session = new Session();
    session.add("Vega", 4, 30);
    assert.equal(session.fill, 0.5);
    session.add("Rigel", 5, 30);
    assert.equal(session.fill, 1);
    assert.equal(session.duration, 270);
});

test("a step moves one frame from planned to captured time", () => {
    const session = new Session();
    session.add("Vega", 2, 20);
    session.add("Rigel", 1, 30);
    for (const [target, elapsed] of [["Vega", 20], ["Vega", 40], ["Rigel", 70]]) {
        session.step();
        assert.equal(session.last, target);
        assert.equal(session.elapsed, elapsed);
        assert.equal(session.duration, 70);
    }
    assert.equal(session.queue.length, 0);
    session.step();
    assert.equal(session.captured, 3);
    assert.equal(session.elapsed, 70);
});
