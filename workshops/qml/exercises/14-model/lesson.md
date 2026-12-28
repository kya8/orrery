# 14 · Targets, rows and roles

Run `./orrery qml run 14`. Each target needs its own duration and **Add**
should insert a new target. The C++ vector is the single source of truth.

## A view onto standard C++ storage

A `QAbstractListModel` adapts a flat sequence to Qt's model/view protocol.
Trace one piece of data from `target_model.hpp` through `target_model.cpp`
to the ListView delegate in `Main.qml`.

- `rowCount({})` counts top-level items. A valid parent gets zero children.
  In this one-column model, `index(1, 0)` identifies the second target.
- `roleNames()` maps integers to names such as `"seconds"`. Custom roles
  begin above Qt's built-in roles. The delegate asks for the matching
  `required property int seconds`.
- `data(index, role)` supplies one value in a `QVariant`, Qt's type-erased
  value container. Qt converts the result for the receiving property.
  An empty QVariant indicates unavailable data.

Views can cache rows. Announce a structural change before touching storage,
perform the change, then complete the announcement. For an insertion at
the beginning the protocol looks like

```cpp
beginInsertRows({}, 0, 0);
targets_.insert(targets_.begin(), target);
endInsertRows();
```

The last index is inclusive. The base class takes care of signaling observers.

## Edit target_model.cpp

1. Supply the correct `SecondsRole` value for each row.
2. In `add_target`, trim the name. Ignore empty names and durations outside
   [1, 90]. Append one valid target using the insertion protocol.

Run `./orrery qml check 14`. The checks inspect actual QML delegates. Add
several targets in the preview and scroll the catalog. The view can destroy
offscreen delegates, so durable state should stay in the model.
