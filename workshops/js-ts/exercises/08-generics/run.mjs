import { best } from "./best.mts";

const targets = [
    { name: "Deneb", altitude: 47, magnitude: 1.25 },
    { name: "Vega", altitude: 39, magnitude: 0.03 },
];

console.log("Highest ", best(targets, target => target.altitude));
// Smaller magnitudes are brighter.
console.log("Brightest", best(targets, target => -target.magnitude));
console.log("Empty sky", best([], target => target.altitude));
