import QtQuick

Canvas {
    required property real illumination
    required property bool waxing

    // Canvas keeps pixels. Ask it to redraw when the model changes.
    onIlluminationChanged: requestPaint()
    onWaxingChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const radius = width / 2 - 1
        ctx.translate(width / 2, height / 2)
        ctx.scale(radius, radius)

        // A unit disk, with the unlit side just visible against the sky.
        ctx.beginPath()
        ctx.arc(0, 0, 1, 0, 2 * Math.PI)
        ctx.fillStyle = "#293c58"
        ctx.fill()
        ctx.strokeStyle = "#8ca2b8"
        ctx.lineWidth = 1 / radius
        ctx.stroke()

        // Walk the bright rim, then return along the terminator, a half ellipse.
        const half_pi = Math.PI / 2
        const bend = (1 - 2 * illumination) * (waxing ? 1 : -1)
        ctx.beginPath()
        ctx.arc(0, 0, 1, -half_pi, half_pi, !waxing)
        for (let i = 0; i <= 64; ++i) {
            const t = half_pi - Math.PI * i / 64
            ctx.lineTo(bend * Math.cos(t), Math.sin(t))
        }
        ctx.fillStyle = "#ffe3a0"
        ctx.fill()

        if (radius < 20)
            return

        ctx.fillStyle = "rgba(7, 23, 41, 0.11)"
        const craters = [[-0.56, -0.19, 0.25], [-0.41, -0.46, 0.14], [-0.12, 0.55, 0.15],
                         [0.35, -0.38, 0.2], [0.61, -0.2, 0.1], [0.46, 0.65, 0.07]]
        for (const [x, y, r] of craters) {
            ctx.beginPath()
            ctx.arc(x, y, r, 0, 2 * Math.PI)
            ctx.fill()
        }
    }
}
