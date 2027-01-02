import { wind_speed } from "./wind.mts";

const previous = 12;
console.log("Previous speed", previous, "km/h");
for (const current of [8, null, 0])
    console.log("Sensor", current, "→ display", wind_speed(current, previous), "km/h");
