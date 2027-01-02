import { readings } from "./station.mjs";

const { live, morning } = readings();
console.log("Live display", live.degrees, "°C");
console.log("Morning log", morning.degrees, "°C");
