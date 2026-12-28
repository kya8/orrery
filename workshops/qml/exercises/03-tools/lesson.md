# 03 · Trace a QML module and use qmllint

Run `./orrery qml run 03` and tap the status pill. The program works. Close the
window and run `./orrery qml lint 03`. Why does the static analyzer still
complain?

## From CMake to pixels

1. `qt_add_qml_module` attaches `Main.qml` to the executable, generates
   metadata for the module `Lab.Console` and packages the document in Qt
   resources. The capitalized filename gives it the type name `Main`.
2. `main.cpp` constructs `QGuiApplication` for a graphical process and then
   `QQmlApplicationEngine`. The engine loads `Main` by module URI and type.
   The engine goes out of scope before the application.
3. `import QtQuick` makes visual types available. A `Window` contains a
   column of items. `visible: true` shows it. A handler toggles the window's
   `online` property. Expressions reading it are reevaluated on changes.

## Your edit

In **Main.qml** use the two diagnostics to find implicit references to the
window's properties. Qualify them with its `id`. In the example below, the
inner object's `text` property depends on the outer object's `count`.

```qml
Item {
    id: panel
    property int count: 4
    Text { text: "Count " + panel.count }
}
```

A bare name can resolve through enclosing scopes. An explicit owner makes
the dependency clear if a child later gains a property with the same name.
Keep both bindings live. Run `./orrery qml check 03` to apply a zero-warning
budget and load the built module offscreen. The C++ check finds the labels
by their `objectName` strings and simulates a change to `online`. Tap again
after the fix.

## Compare the next preview

In this lesson, change a label and rerun `./orrery qml run 03` to rebuild the
embedded QML. Starting with 04, the preview reads QML directly from disk
for fast iteration. See `workshops/qml/docs/tooling.md` for the formatter,
language server, import tracing and CMake targets.
