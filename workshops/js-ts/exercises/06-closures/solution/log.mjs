export function make_log(station) {
    let serial = 0;
    return target => ({ station, target, serial: ++serial });
}
