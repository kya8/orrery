import QtQuick
import QtTest

Item {
    id: scene
    width: 640
    height: 420
    Main {}

    TestCase {
        name: "ModeCards"
        when: windowShown

        function test_required_inputs() {
            for (const input of ["accent", "title"]) {
                const props = {title: "Comet", accent: "#deaf11"}
                delete props[input]
                const component = Qt.createComponent("ModeCard.qml")
                verify(component.status === Component.Ready, component.errorString())
                const incomplete = createTemporaryObject(component, scene, props)
                verify(incomplete === null, "Declare " + input + " as a required property.")
            }
        }

        function test_independent_instances() {
            const component = Qt.createComponent("ModeCard.qml")
            const a = createTemporaryObject(component, scene, {title: "Sun", accent: "#dea111"})
            const b = createTemporaryObject(component, scene, {title: "Stars", accent: "#7654aa"})
            verify(a && b, "A card with both inputs should be usable.")
            for (const card of [a, b]) {
                compare(findChild(card, "caption").text, card.title, "Display each card's own title.")
                compare(findChild(card, "swatch").color, card.accent, "Bind the swatch to its accent.")
            }
            a.title = "Comet"
            a.accent = "#aabbcc"
            compare(findChild(a, "caption").text, "Comet", "Keep the title live.")
            compare(findChild(a, "swatch").color, a.accent, "Keep the accent live.")
            compare(findChild(b, "caption").text, "Stars")
        }
    }
}
