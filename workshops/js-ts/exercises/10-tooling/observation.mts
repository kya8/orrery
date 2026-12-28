type Observation = { target: string; frames: number; seconds: number };

export function log_entry({ target, frames, seconds }: Observation): string {
    const total = frames * seconds;
    return `${target} · ${Math.floor(total / 60)}m ${total % 60}s`;
}
