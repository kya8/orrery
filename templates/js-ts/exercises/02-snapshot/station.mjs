export function readings() {
    const station = { degrees: 6 };
    const live = station;
    const morning = { ...station };
    station.degrees = 9;
    return { live, morning };
}
