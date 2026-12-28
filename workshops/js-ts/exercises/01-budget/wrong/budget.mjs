const budget = 240;

export function exposure(frames, seconds) {
    const duration = Math.min(budget, frames * seconds);
    return { duration, fill: duration / budget };
}
