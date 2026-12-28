import { best } from "./best.mts";

const name = best(["M31", "Rigel"], item => item.length);
export const display: string = name ?? "none";

const catalog = [{ name: "Moon", altitude: 45 }] as const;
const target = best(catalog, item => item.altitude);
export const altitude: number | undefined = target?.altitude;

// @ts-expect-error The result can be missing.
export const unsafe_name = target.name;
// @ts-expect-error A score must be numeric.
best([1, 2], item => String(item));
