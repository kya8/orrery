// TODO Let the caller choose the item type. Scores are always numbers.
export function best(items: readonly number[], score: (item: number) => number): number | undefined {
    let winner: number | undefined;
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
