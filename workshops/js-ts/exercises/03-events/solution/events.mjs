export async function capture(targets, expose) {
    for (const target of targets) {
        await expose(target);
    }
}
