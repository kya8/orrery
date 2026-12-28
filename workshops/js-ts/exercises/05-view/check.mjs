import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { runInNewContext } from "node:vm";

class Slider extends EventTarget {
    constructor(value) {
        super();
        this.valueAsNumber = value;
    }

    get value() {
        return String(this.valueAsNumber);
    }

    move(value) {
        this.valueAsNumber = value;
        this.dispatchEvent(new Event("input"));
    }
}

test("the meter redraws immediately and follows both sliders", () => {
    const frames = new Slider(3);
    const seconds = new Slider(20);
    const elements = { frames, seconds, count: {}, time: {}, clock: {}, meter: {} };
    const document = { getElementById: id => elements[id] };
    const source = readFileSync(new URL("./view.js", import.meta.url), "utf8");
    runInNewContext(source, { document }, { filename: "view.js" });

    assert.equal(elements.clock.textContent, "60", "Draw the initial scene.");
    frames.move(9);
    assert.equal(elements.clock.textContent, "180", "Update the display as the frame count changes.");
    assert.equal(elements.count.textContent, "9");
    seconds.move(30);
    assert.equal(elements.clock.textContent, "270", "Listen to the seconds control as well.");
    assert.equal(elements.time.textContent, "30 s");
    assert.equal(elements.meter.value, 240, "Stop the meter at the budget.");
    frames.move(2);
    assert.equal(elements.meter.value, 60, "Keep listening after the first adjustment.");
});
