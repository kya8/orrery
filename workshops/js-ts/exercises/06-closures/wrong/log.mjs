let serial = 0;

export function make_log(station) {
    return target => ({ station, target, serial: ++serial });
}
