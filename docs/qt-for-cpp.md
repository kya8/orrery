# Qt for a C++ programmer

[Course map](../README.md) · [First exercise](../exercises/01-kit/lesson.md) · [Builds and tools](tooling.md)

## Read a Qt Quick program in three passes

**Start with C++.** Open [lesson 03's main](../exercises/03-tools/main.cpp).
`QGuiApplication` initializes GUI services. `QQmlApplicationEngine` knows
how to resolve a QML module, construct its objects and evaluate JavaScript.
The call to `loadFromModule` creates a window. `app.exec()` runs an event
loop that dispatches input, timers, queued calls and other events.

**Read the object declarations.** Open [Main.qml](../exercises/03-tools/Main.qml).
QML is the language. Qt Quick is the library of visual types. Qt Quick
Controls adds higher-level widgets such as buttons and sliders. A QML
document defines a type by describing one root object and its children.
Instantiating it twice gives you two independent trees.

**Find the state and follow a change.** Locate `online`, the handler that
writes it and the expressions that read it. Pause the station. A single
write changes both text and color. Most UI work in this course is deciding
who owns each piece of state and what should depend on it.

## A first translation

Imagine a view backed by a struct with two inputs and a computed getter.

```cpp
struct Batch {
    int frames = 3;
    int seconds = 10;
    int duration() const { return frames * seconds; }
};
```

Here is a QML component for the same idea. It paints nothing on its own.

```qml
import QtQml

QtObject {
    id: batch
    property int frames: 3
    property int seconds: 10
    readonly property int duration: frames * seconds

    function addFrame(): void {
        frames += 1
    }
    onDurationChanged: console.log("New duration", batch.duration)
}
```

Calling `addFrame()` changes the input and QML recomputes `duration`.
Clients can bind to the result. A QML property normally has a generated
change signal. The equivalent observer hook on a classic C++ `Q_PROPERTY`
is the signal named by `NOTIFY`.

### Declarations, bindings and commands

| Expression | Meaning |
|---|---|
| `id: meter` | Give an object a local identifier in this component. No quotes. |
| `objectName: "meter"` | Store a string available to `QObject::findChild` and test tools. |
| `property int value: 2` | Declare a new typed property with an initial value. |
| `width: parent.width / 2` | Bind an existing property to a calculation. |
| `readonly property int total: a + b` | Expose a derived value whose definition the caller can't replace. |
| `required property string label` | Require a caller or a model role to supply a value at creation. |
| `property alias level: dial.value` | Give callers another name for the actual property. No second copy. |
| `signal accepted(int count)` | Declare a typed event. Emit it by calling `accepted(3)`. |
| `onAccepted: function(count) { … }` | Run JavaScript each time the signal arrives. |

A binding records the observable properties read **during evaluation**.
For `online ? sensor.value : 0` the dependencies can change as the condition
changes. Keep the expression cheap and free of side effects. Avoid relying on
the order in which independent bindings run.

An imperative `meter.width = 80` replaces a width binding. You can install
another one with `meter.width = Qt.binding(() => panel.width / 2)`.
See it happen in [Binding bench](../demos/bindings/README.md).
For normal UI code, bind once and change the inputs.

## Qt identity and lifetime

An ordinary value class can remain pure C++23. Keep algorithms and containers
there until the UI needs to observe or call something. A `QObject` adds
identity, runtime metadata, connections, event handling and a thread
affinity. Copying or moving a connected object would invalidate its identity.
Keep one stable instance and pass references or pointers to it.

| Ownership arrangement | What keeps the object alive? |
|---|---|
| Local `QObject` with no parent | Ordinary C++ scope. In [Binding bench](../demos/bindings/main.cpp), `Gain` is constructed before the engine and destroyed after it. |
| Heap child given a `QObject` parent | The parent deletes its children. Avoid an independent owning smart pointer to the same child. |
| `Exposure { … }` in [lesson 11](../exercises/11-properties/Main.qml) | QML creates and manages the instance. Consume the reference without deleting it. |
| Non-owning C++ pointer to a QObject that might disappear | `QPointer<T>` clears when the QObject is destroyed. Check it at use time. |

Visual parenting is a separate relationship. A `QQuickItem`'s visual parent
determines its coordinates and place in the scene. The QObject parent
determines destruction. They often coincide. Reparenting graphics alone
doesn't specify your C++ lifetime strategy.

Prefer returning values or exposing an existing object through a typed
property. A QObject pointer returned by an explicitly invoked C++ method
can acquire JavaScript ownership. Decide ownership deliberately before
returning such pointers. For an object kept by C++, you can specify
`QQmlEngine::CppOwnership` via `QQmlEngine::setObjectOwnership`.

## Signals, calls and threads

`signals:` declares functions whose bodies are generated by `moc`. Ordinary
member functions and lambdas work as receivers with typed `connect`. An
`emit` may synchronously enter arbitrary subscriber code before it returns.
Restore invariants before notifying anyone. This is why lesson 11 stores
the new value before notifying the UI.

A context object in a lambda connection gives Qt a lifetime boundary and a
destination thread for queued work. It does **not** extend the lifetime of
other references captured by the lambda. Use value captures where possible.
For queued delivery, the arguments must be copyable and known to Qt's
meta-type system. Custom data types may need registration.

Keep Qt Quick items and the models they use on the GUI thread. For expensive
work, snapshot inputs, compute plain values on a worker and deliver results
back with a queued connection. Apply model changes there. A timer lets other
events run between callbacks. Each callback itself still needs to be short.

## Pick a boundary deliberately

| Need | Tool and example |
|---|---|
| The UI needs the current value, including after creation | `Q_PROPERTY` with `READ` and `NOTIFY`, plus `WRITE` if editable. See [11](../exercises/11-properties/lesson.md). |
| QML requests an action or asks a pure question | `Q_INVOKABLE` or a public slot. Expose small inputs and outputs. See [12](../exercises/12-methods/lesson.md). |
| C++ announces an occurrence | Signal arguments plus a QML handler or `Connections`. See [13](../exercises/13-connections/lesson.md). |
| The view needs a changing list | `QAbstractListModel` over standard storage. See [14](../exercises/14-model/lesson.md) and [15](../exercises/15-capstone/lesson.md). |
| QML should create instances | `QML_ELEMENT` and a registered module. See [Moon](../demos/observatory/moon.hpp). |
| C++ already has the instance | A typed `required property` initialized with `setInitialProperties`. See [Gain](../demos/bindings/gain.hpp). |

Use `QString` at the text boundary and convert deliberately if your domain
uses UTF-8. QML `int` is signed 32-bit and `real` is double precision.
JavaScript numbers cannot represent every 64-bit integer exactly. An opaque
identifier can travel as text. Avoid a generic `QVariant` where a precise
type is known. A model's `data()` is a natural exception because each role
can have a different type.

### Predict the failure

1. A slider changes a C++ field. Direct logging sees the new value. A bound
   label still shows the old one. Check the `NOTIFY` path and whether an
   assignment replaced the label's binding.
2. A list updates only after scrolling. Inspect `dataChanged` and its roles.
   Insertions and removals need their own begin/end calls around mutation.
3. A tap freezes the entire window. Check for blocking work on the event
   loop before investigating the animation.

[Continue with the exercises](../README.md#course-map)
