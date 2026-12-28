export type Job = Readonly<{ target: string; frames: number; seconds: number }>;
type Camera = (target: string, seconds: number) => Promise<void>;
type Report =
    | { kind: "done"; elapsed: number }
    | { kind: "paused"; elapsed: number; next: string };

export async function shift(jobs: readonly Job[], budget: number, expose: Camera): Promise<Report> {
    let elapsed = 0;
    for (const job of jobs) {
        for (let frame = 0; frame < job.frames; ++frame) {
            if (elapsed + job.seconds > budget)
                return { kind: "paused", elapsed, next: job.target };
            await expose(job.target, job.seconds);
            elapsed += job.seconds;
        }
    }
    return { kind: "done", elapsed };
}
