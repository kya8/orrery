import { exposure } from "./budget.mjs";

for (const [frames, seconds] of [[3, 20], [6, 20], [8, 30], [9, 30]]) {
    const { duration, fill } = exposure(frames, seconds);
    console.log(`${frames} × ${seconds} s  →  ${duration} s  ·  meter ${fill * 100}%`);
}
