import QtQuick

Rectangle {
    gradient: Gradient {
        GradientStop { position: 0; color: "#0b162c" }
        GradientStop { position: 0.55; color: "#264d75" }
        GradientStop { position: 0.85; color: "#bb7f89" }
        GradientStop { position: 1; color: "#ffb977" }
    }

    // Keep the static scenery separate from the moving MoonFace.
    Canvas {
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            // Deterministic positions keep the same stars on every resize.
            for (let i = 1; i < 150; ++i) {
                const x = (Math.sin(i * 74) * 0.5 + 0.5) * width
                const y = (i * 0.618 % 1) * height * 0.8
                if (y < 100 && (x < 270 || x > width - 160))
                    continue
                ctx.fillStyle = i % 4 ? "#91aecb" : "#ffffff"
                ctx.beginPath()
                ctx.arc(x, y, i % 8 ? 0.85 : 1.7, 0, Math.PI * 2)
                ctx.fill()
            }

            function ridge(color, points) {
                ctx.fillStyle = color
                ctx.beginPath()
                ctx.moveTo(0, height)
                for (const [x, y] of points)
                    ctx.lineTo(width * x, height * y)
                ctx.lineTo(width, height)
                ctx.fill()
            }

            ridge("#525077", [[0, 0.76], [0.12, 0.68], [0.34, 0.81], [0.4, 0.77],
                              [0.56, 0.86], [0.81, 0.72], [1, 0.78]])
            ridge("#2b3858", [[0, 0.8], [0.15, 0.75], [0.4, 0.88], [0.56, 0.9],
                              [0.7, 0.8], [0.8, 0.82], [1, 0.67]])
            ridge("#152233", [[0, 0.79], [0.2, 0.85], [0.5, 0.96], [0.7, 0.88],
                              [0.8, 0.83], [0.9, 0.83], [1, 0.86]])

            // A small observatory with its telescope pointed up and left.
            ctx.translate(width * 0.85, height * 0.83)
            const scale = Math.min(width / 820, height / 440)
            ctx.scale(scale, scale)
            ctx.fillRect(-34, -42, 68, 48)
            ctx.beginPath()
            ctx.arc(0, -45, 30, Math.PI, Math.PI * 2)
            ctx.fill()
            ctx.fillRect(-36, -46, 72, 5)
            ctx.fillStyle = "#ffe3a0"
            for (let i = -1; i <= 1; ++i)
                ctx.fillRect(15 * i - 3, -30, 6, 12)
            ctx.translate(0, -45)
            ctx.rotate(0.6)
            ctx.fillStyle = "#152233"
            ctx.fillRect(-58, -6, 48, 12)
            ctx.fillRect(-60, -9, 7, 18)
        }
    }
}
