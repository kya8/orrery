export async function trace(wait) {
    const log = [];
    async function expose() {
        log.push("open");
        await Promise.resolve();
        log.push("close");
    }

    const frame = expose();
    if (wait)
        await frame;
    log.push("reported");
    await frame;
    return log;
}
