import { shift } from "./shift.mts";

const jobs = [
    { target: "M 31", frames: 2, seconds: 30 },
    { target: "Altair", frames: 2, seconds: 20 },
];

for (const budget of [80, 99, 100]) {
    console.log(`\nShift · ${budget} seconds booked`);
    const report = await shift(jobs, budget, async (target, seconds) => {
        console.log(`  ${target} · ${seconds} s`);
    });
    const status = report.kind === "done" ? "Complete" : `Paused before ${report.next}`;
    console.log(`${status} after ${report.elapsed} s`);
}
