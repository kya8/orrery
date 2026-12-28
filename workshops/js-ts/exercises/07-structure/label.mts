// TODO Describe just the fields the label needs.
export type Pointing = {
    name: string;
    altitude: number;
    magnitude: number;
};

export function label(target: Pointing): string {
    return `${target.name} · ${target.altitude}°`;
}
