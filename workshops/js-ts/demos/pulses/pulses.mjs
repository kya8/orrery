import { setImmediate as next_turn } from "node:timers/promises";

async function expose(mark) {
    mark("call", "Open the shutter");
    await Promise.resolve();
    mark("await", "First pulse");
    await Promise.resolve();
    mark("await", "Second pulse");
}

export async function observe(mark) {
    mark("call", "Request exposure");
    const frame = expose(mark);
    frame.then(() => mark("then", "Store the frame"));
    queueMicrotask(() => mark("microtask", "Read the guide star"));
    mark("call", "Continue at the console");

    await next_turn();
    mark("next turn", "Report the result");
}
