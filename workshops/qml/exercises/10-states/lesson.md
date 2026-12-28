# 10 · States and transitions

Run `./orrery qml run 10`. Tap the observatory roof. The request changes, but
the roof stays closed. Keep the request, the destination and the motion
separate while you wire them together.

## Describe the destination

Every `Item` has a `state` string. The empty string selects its base
configuration. A named `State` can temporarily override properties using
`PropertyChanges`. Leaving the state normally restores the previous values or
bindings. A `Transition` specifies how to move between configurations.

```qml
Rectangle {
    id: lamp
    property bool dimmed: false
    opacity: 1
    state: dimmed ? "low" : ""
    states: State {
        name: "low"
        PropertyChanges { lamp.opacity: 0.3 }
    }
    transitions: Transition {
        NumberAnimation {
            properties: "opacity"
            duration: 200
        }
    }
}
```

The ternary operator works as in C++. Here it forms a binding to the input
flag. The animation interpolates a numeric property over milliseconds. A
transition with no `from` or `to` filter matches both directions. Qt drives the
frames through the event loop, so a manual loop or sleep on the UI thread would
get in the way.

## Your edit

In `Main.qml`, switch the roof to the `"open"` state whenever `dome.opened` is
true, and back to the base state otherwise. In the open state the bottom of the
roof must sit at the top of its parent, even after a resize. Keep the 360 ms
transition and animate the right coordinate. The parent's `clip` hides the part
outside its bounds.

Run `./orrery qml check 10`. Tap again while the roof is moving. For an
experiment, compare `Easing.Linear` with `Easing.InOutCubic`. Notice how the
same duration can feel very different.
