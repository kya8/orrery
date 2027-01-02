# Keep the ink gauge honest

The printer reports 50% cyan ink. The bar looks half full. What will
happen if you click the panel, then make the window wider?

In QML, a property binding describes a relationship. For example,
`height: frame.height / 2` keeps an item half as tall as the item
with `id: frame`. Qt updates the height when the frame changes size.

## Task

In `Main.qml`, find the rectangle named `ink`. Change its width so
it always fills the percentage of the track shown on the panel.
A reading of 25 means one quarter of the current track width.

Click several times and resize the window. Check the empty and full
levels too.

```sh
./orrery {{workshop}} run {{id}}
./orrery {{workshop}} check {{id}}
```
