export async function capture(targets, expose) {
    // TODO Keep the camera on one target at a time and wait for the last frame.
    targets.forEach(async target => {
        await expose(target);
    });
}
