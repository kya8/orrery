import { make_log } from "./log.mjs";

const east = make_log("East");
const west = make_log("West");
for (const entry of [east("Vega"), west("M 31"), east("Rigel"), west("Vega")]) {
    console.log(`${entry.station} #${entry.serial} · ${entry.target}`);
}
