export type StationState =
    | { kind: "idle" }
    | { kind: "tracking"; target: string }
    | { kind: "fault"; code: number };

export function describe(state: StationState): string {
    switch (state.kind) {
        case "idle": return "Idle";
        // TODO Handle the states that carry data.
    }
    const unhandled: never = state;
    return unhandled;
}
