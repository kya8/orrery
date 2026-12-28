import { describe } from "./state.mts";

for (const state of [
    { kind: "idle" },
    { kind: "tracking", target: "Deneb" },
    { kind: "fault", code: 0 },
    { kind: "fault", code: 27 },
]) {
    console.log(describe(state));
}
