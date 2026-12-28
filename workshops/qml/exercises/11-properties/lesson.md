# 11 · A writable exposure

The next five labs build parts of a simulated night camera. No camera hardware
is used. Run `./orrery qml run 11` and press **+ 5 s**. The setter runs, but
the screen stays at 15 s.

## Follow a write

Open `CMakeLists.txt`, `exposure.hpp` and `Main.qml` side by side.

- `qt_add_qml_module` builds the backing library and a plugin for
  `Lab.Properties`. The Qt meta-object compiler (moc) generates support code
  for `Q_OBJECT`. `QML_ELEMENT` tells the QML type registrar to expose this
  class as `Exposure`.
- `import Lab.Properties` makes that type available. QML constructs and manages
  the instance declared as `Exposure { id: exposure }`. A QObject has identity
  and cannot be copied. Don't give this QML-owned instance a second owner.
- The left side of `exposure.seconds += 5` invokes the WRITE function.
  READ and WRITE name ordinary C++ member functions. The backing field
  stays private. `Q_PROPERTY` describes this API to Qt's meta-object system.
- The binding for `totalSeconds` reads `exposure.seconds`. The engine observes
  the NOTIFY signal and reevaluates the binding when you emit it. moc generates
  the signal's function body. You decide when to call it.

## Edit exposure.hpp

In `set_seconds`, clamp every request to [1, 90]. If the **effective** value
changed, store it and emit `secondsChanged()` exactly once. Otherwise do
nothing.

Run `./orrery qml check 11`. A SignalSpy counts events and a second check reads
the dependent binding. Why would moving the emission above the assignment break
it?

Try the buttons again. Eight 20-second frames should give 160 seconds of light.
