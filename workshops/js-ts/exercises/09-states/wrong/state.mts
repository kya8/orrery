export type StationState =
    | { kind: "idle" }
    | { kind: "tracking"; target: string }
    | { kind: "fault"; code: number };

export function describe(state: StationState): string {
    switch (state.kind) {
        case "idle": return "Idle";
        case "tracking": return `Tracking ${state.target}`;
        case "fault": return `Fault ${state.code || "unknown"}`;
    }
    const unhandled: never = state;
    return unhandled;
}
