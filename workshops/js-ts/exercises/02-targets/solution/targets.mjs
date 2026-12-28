export function queue_visible(targets) {
    return targets
        .filter(target => target.altitude >= 30)
        .map(target => ({ ...target }));
}
