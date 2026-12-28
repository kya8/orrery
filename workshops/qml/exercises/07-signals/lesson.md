# 07 · Signals and handlers

Run `./orrery qml run 07`. Set a burst size, press Capture twice, then pick
another size and press again. The button knows the requested burst size. The
page owns the running total.

## Send an event across a component boundary

A signal describes an event with typed arguments. Calling it delivers a
notification. A handler is JavaScript that runs on delivery. By convention the
signal `sampleReady` has a handler named `onSampleReady`.

```qml
// Fragment of Sensor.qml
signal sampleReady(real reading)
function simulate() {
    sampleReady(4.5)
}
```

```qml
// Fragment of the owner
Sensor {
    onSampleReady: function(reading) {
        panel.latest = reading
    }
}
```

This is the declarative counterpart of wiring up `QObject::connect` with a
lambda. Within the UI thread, normal signal delivery is synchronous. The
emitting component can work with zero or many listeners. Its API describes what
happened, independent of what the owner does in response.

Use a binding for **current state** and a signal for **an occurrence**. Two
consecutive bursts of the same size are still two captures. A property change
handler such as `onBurstSizeChanged` would miss both of them if the size stayed
the same.

## Your edit

- In `Shutter.qml`, emit `captured` once per tap with the current `burstSize`.
- In `Main.qml`, handle the signal by adding its argument to `frames`. Keep the
  previous total. A slider change alone should never save frames.

Run `./orrery qml check 07`. The test uses a `SignalSpy` to record arguments,
then separately emits two events to check the receiver.

Try logging the total before and after the handler's update with
`console.log(panel.frames)`.
