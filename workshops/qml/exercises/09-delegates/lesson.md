# 09 · Models and delegates

Run `./orrery qml run 09`, shrink the window and scroll the observing queue.
Look at the five records in `Main.qml`. Each row needs a name and duration, and
tapping a row should select it.

## Describe one row

A **model** supplies rows of data. A **role** is a named field in one row. A
**view** decides which rows are needed and creates instances of a **delegate**
component for them. The delegate below gets a string named `city` from each
record and a zero-based position named `index` from the view.

```qml
ListView {
    width: 200
    height: 120
    model: ListModel {
        ListElement { city: "Oslo" }
        ListElement { city: "Lima" }
    }
    delegate: Text {
        required property string city
        required property int index
        text: (index + 1) + ". " + city
    }
}
```

Imagine a C++ vector of records with notifications for insertions, removals and
changes. Later, a C++ model can provide the same roles. Keep durable state in
that model or its owner. A view may discard offscreen delegates, and a row's
index may change after an insertion.

`pragma ComponentBehavior: Bound` ties nested components to their creation
context. It makes references to outer IDs such as `queue` explicit to QML
tooling. Use required properties for the data supplied by the view. The
attached boolean `ListView.isCurrentItem` already drives each row's highlight.

## Your edit

In the delegate rectangle in `Main.qml` declare three required properties, a
string `targetName`, an integer `minutes` and an integer `index`. Bind the two
labels to the record, with a space and `min` after the number. Update
`queue.currentIndex` from the tapped row.

Run `./orrery qml check 09`. It edits a duration and inserts a target before
the existing rows. Try adding another `ListElement` and scrolling to it.
