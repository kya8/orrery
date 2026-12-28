import { setImmediate as next_turn } from "node:timers/promises";
import { capture } from "./events.mjs";

async function expose(target) {
    console.log("Open  ", target);
    await next_turn();
    console.log("Close ", target);
}

await capture(["Vega", "M 31", "Rigel"], expose);
console.log("Session complete");
