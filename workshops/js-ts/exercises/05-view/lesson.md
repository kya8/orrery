# 05 · Wire a live meter

Open the browser preview with `./orrery js-ts run 05`. Drag
the sliders. The thumbs move but the readings freeze at their starting
values. Reload the page after each edit.

## Connect the controls

The browser builds the Document Object Model (DOM) from `index.html`.
The script tag comes after the controls so those elements already exist
when `view.js` looks them up by ID. A classic script lets this page run
directly from disk.

```js
const gain = document.getElementById("gain");
function report() {
    console.log(gain.valueAsNumber);
}
gain.addEventListener("input", report);
```

Think of registering a C++ callback. Passing `report` gives the browser
a function to call later. Writing `report()` would call it immediately
and pass its return value. An `input` event fires as the value changes,
while `change` can wait until the user commits the edit.

## Your edit

In `view.js`, follow `refresh` from the sliders' numeric values to the
clock and meter. It already draws the initial scene. Use
`addEventListener` on each slider to refresh the scene on every `input`
event. Keep the first draw too.

Run `./orrery js-ts check 05`. The check simulates the two
controls in Node. In the browser, drag to eight frames at 30 seconds,
then nine. The meter should stay full while the clock reaches 270.
Try the arrow keys with a slider focused.
