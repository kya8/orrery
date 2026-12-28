const budget = 240;

export function exposure(frames, seconds) {
    const duration = frames * seconds;
    return { duration, fill: Math.min(1, duration / budget) };
}
