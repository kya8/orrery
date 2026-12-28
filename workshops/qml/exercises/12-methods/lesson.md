# 12 · A frame budget in C++

The telescope is booked for five minutes. Predict how many complete frames
fit into that time and give the plan a printable label.

## A public method at the language boundary

A C++ caller can see every public member through the header. A QML caller
uses the meta-object. Mark a public function `Q_INVOKABLE` to add it to
that interface. A public Qt slot is callable from QML as well.

```cpp
Q_INVOKABLE int square(int n) const { return n * n; }
```

```qml
readonly property int area: calculator.square(side)
```

For these small inputs, QML `int` maps directly to C++ `int`. The engine
converts QML strings to and from `QString`, Qt's Unicode string type. Keep
the arithmetic independent of Qt. Use Qt-friendly types where values cross
the boundary. Never retain a reference to a temporary converted argument.

The binding above reads `side` each time it runs. Reading a private C++ field
inside `square` would give QML no way to track that field. Pass observable
inputs explicitly and keep functions used in bindings free of side effects.
They can run more often than you expect.

## Edit planner.hpp and Main.qml

1. Implement `frames_for(budget, seconds)`. Both arguments are in seconds.
   Return zero if either is nonpositive. Otherwise count complete frames.
2. Expose the provided `label` method to QML. Keep its formatting intact.
3. Bind `caption` to the result of calling it with `targetName` and `frames`.

Run `./orrery qml check 12`, then `./orrery qml run 12`. Set the duration to 35
seconds. You should have eight frames and 20 seconds to spare. Clear the target
name.
