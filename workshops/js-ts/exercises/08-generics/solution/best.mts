export function best<T>(items: readonly T[], score: (item: T) => number): T | undefined {
    let winner: T | undefined;
    let highest = -Infinity;
    for (const item of items) {
        const value = score(item);
        if (value > highest) {
            winner = item;
            highest = value;
        }
    }
    return winner;
}
