# 13 · Shutter signals

Run `./orrery qml run 13`. Erase the target and press Return. Now enter a name
and press Capture. Only the rejection reaches the screen so far.

## Trace the round trip

1. Enter and the button share a QML signal, `requested(string targetName)`.
   Its `onRequested` handler calls the C++ invokable `shutter.capture`.
2. The C++ side owns the sequence number and validates the input. It can
   publish two kinds of event, each with its own typed arguments.
3. A `Connections` object subscribes to signals from its `target`. A function
   named `onRejected` receives the arguments of `rejected` in order.
   You can also put the handler directly in the `Shutter` declaration.
   Connections is useful when the listener lives elsewhere in the UI.

Signals are events. Late subscribers miss earlier emissions. For state that
a newly created view must read immediately, use a readable property as in
lesson 11. Here the display remembers the last received event.

These objects are on one thread and the handlers run synchronously. A C++
receiver can subscribe using `QObject::connect`, for example

```cpp
QObject::connect(shutter, &Shutter::captured, this, &Log::record);
```

Here `shutter` is a pointer and `this` is a QObject-derived Log instance.
Destroying either endpoint automatically tears down the connection.

## Edit shutter.hpp and Main.qml

- On success advance this instance's counter by one. Emit `captured` once
  with the new number, starting at 1, and the trimmed name.
- In `onCaptured`, copy those arguments into `root.count` and `root.status`.
  Keep the pulse and rejection path intact.

Run `./orrery qml check 13`. Two independent shutters should each start at 1.
