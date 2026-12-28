import { log_entry } from "./observation.mts";

console.log(process.versions.bun ? "Bun" : "Node.js", "· Observation log");
console.log(log_entry({ target: "Vega", frames: 4, seconds: 20 }));
console.log(log_entry({ target: "M 31", frames: 9, seconds: 30 }));
