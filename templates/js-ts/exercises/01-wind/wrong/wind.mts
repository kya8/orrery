export function wind_speed(current: number | null, previous: number): number {
    return current || previous;
}
