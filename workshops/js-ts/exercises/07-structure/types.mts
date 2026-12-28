import { label } from "./label.mts";

const catalog = { name: "Vega", altitude: 58, magnitude: 0.03 };
const handwritten = { name: "Rigel", altitude: 34 };
export const labels: string[] = [label(catalog), label(handwritten)];

// @ts-expect-error A name alone gives no altitude.
label({ name: "Rigel" });
// @ts-expect-error An altitude alone gives no name.
label({ altitude: 34 });
// @ts-expect-error Altitude must be numeric.
label({ name: "Rigel", altitude: "34" });
