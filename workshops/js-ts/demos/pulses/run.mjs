import { observe } from "./pulses.mjs";

let sequence = 0;
await observe((source, event) => {
    console.log(`${++sequence}   ${source.padEnd(12)}${event}`);
});
