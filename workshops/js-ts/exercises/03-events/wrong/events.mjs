export async function capture(targets, expose) {
    await Promise.all(targets.map(target => expose(target)));
}
