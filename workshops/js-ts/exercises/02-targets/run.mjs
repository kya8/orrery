import { queue_visible } from "./targets.mjs";

const catalog = [
    { name: "Vega", altitude: 67, frames: 2 },
    { name: "M 31", altitude: 12, frames: 4 },
    { name: "Rigel", altitude: 30, frames: 3 },
];

const queue = queue_visible(catalog);
console.log("Queued:", queue.map(target => target.name).join(", "));
queue[0].frames += 1;
console.log("Vega frames after adding one to the queue");
console.log("  Queue  ", queue[0].frames);
console.log("  Catalog", catalog[0].frames);
