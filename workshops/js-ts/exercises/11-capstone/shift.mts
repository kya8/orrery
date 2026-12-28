export type Job = Readonly<{ target: string; frames: number; seconds: number }>;
type Camera = (target: string, seconds: number) => Promise<void>;
type Report =
    | { kind: "done"; elapsed: number }
    | { kind: "paused"; elapsed: number; next: string };

export async function shift(jobs: readonly Job[], budget: number, expose: Camera): Promise<Report> {
    // TODO Schedule complete frames, pausing before the first one that won't fit.
    return { kind: "done", elapsed: 0 };
}
