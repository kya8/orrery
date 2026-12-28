export type Pointing = {
    name: string;
    altitude?: number;
};

export function label(target: Pointing): string {
    return `${target.name} · ${target.altitude}°`;
}
