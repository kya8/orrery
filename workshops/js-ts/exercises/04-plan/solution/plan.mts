export type Plan = {
    frames: number;
    seconds: number;
};

function positive_integer(value: unknown): value is number {
    return typeof value === "number" && Number.isSafeInteger(value) && value > 0;
}

export function read_plan(input: unknown): Plan | undefined {
    if (typeof input !== "object" || input === null ||
        !("frames" in input) || !("seconds" in input)) {
        return undefined;
    }
    const { frames, seconds } = input;
    if (!positive_integer(frames) || !positive_integer(seconds)) {
        return undefined;
    }
    return { frames, seconds };
}
