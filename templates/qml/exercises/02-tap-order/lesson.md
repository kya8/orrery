# Stamp a ticket

The print queue starts at ticket 40. A click records two numbers.
Will they match?

Calling `panel.stamp()` emits a signal. Its local QML handler,
`onStamp`, runs before the call returns. Read the click handler in
order, pausing at the signal to trace what its handler does.

```qml
onStamp: panel.ticket += 1

MouseArea {
    anchors.fill: parent
    onClicked: {
        panel.before = panel.ticket
        panel.stamp()
        panel.after = panel.ticket
    }
}
```

## Task

Predict the before and after numbers for the first two clicks.
Run the panel and click twice, checking each pair separately.

```sh
./orrery {{workshop}} run {{id}}
```

What would the first pair look like if the stamp happened later?
Once you can explain the difference, press **Enter** or run

```sh
./orrery {{workshop}} complete {{id}}
```
