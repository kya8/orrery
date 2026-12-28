export type Plan = {
    frames: number;
    seconds: number;
};

export function read_plan(input: unknown): Plan | undefined {
    return input as Plan;
}
