# 02 · Send a signal through the event loop

Run `./orrery qml run 02`. A beacon emits two pulses. The receiver should see
both **after** the sending code has finished. There is only one thread.

## Follow the lifetimes

In `beacon.hpp`, `QObject` supplies identity, connections and thread affinity.
The `Q_OBJECT` macro declares meta-object support. Qt's meta-object compiler
(`moc`) generates the signal implementation and metadata. CMake's `AUTOMOC`
handles the build because the header is listed on the target.

In `main.cpp`, `QTimer::singleShot(0, ...)` schedules the send operation for
the event loop. `app.exec()` pumps events until the application quits. `emit`
marks a signal call for human readers. Its presence doesn't decide when a
receiver runs.

```cpp
QObject::connect(&sensor, &Sensor::reading, &app,
                 [](int value) { std::cout << value; },
                 Qt::AutoConnection);
```

A connection names a sender, a signal member pointer, a context object and
a callable. Qt disconnects it when either object dies. The context also tells
Qt which thread's event loop handles queued calls. In the example, the
callable is copied. Any references in its captures must remain valid.

## Your edit

In **main.cpp** connect the existing `receive` lambda to the beacon's `pulse`
signal, using `app` for the context. Try the default connection first and
inspect the log. Then explicitly request delivery through the event queue.

- A direct call executes inside the emitting function.
- A queued call posts a copy of the arguments for later delivery.
- Auto chooses direct delivery if the receiving context lives in the
  emitting thread, queued otherwise.

The final `invokeMethod` posts another call to that same queue. It checks
that the marker 0 was recorded before 7 and 9. This gives deterministic
feedback without a sleep. Run `./orrery qml check 02`.

Predict what would happen if the receiver captured a local variable of the
timer callback by reference. When would its lifetime end?
