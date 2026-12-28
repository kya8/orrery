export function make_log(station) {
    // TODO Number entries independently for each log.
    return target => ({ station, target, serial: 1 });
}
