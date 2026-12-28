# 06 · Independent logbooks

Two stations alternate observations. Predict the four serial numbers in
`run.mjs`, then try `./orrery js-ts run 06`. Each station
should keep a log of its own.

## Where does the state live?

`export` makes a function available by name to another module. A function
can also return a function. That returned function can keep using a local
variable of the call that created it. This combination is a **closure**.

```js
export function make_dimmer() {
    let level = 0;
    return step => {
        level += step;
        return level;
    };
}

const adjust = make_dimmer();
adjust(3);
adjust(2);
```

The second adjustment returns 5. As with a stateful C++ lambda, the
state survives the factory call. JavaScript keeps the captured binding
alive automatically. A second `make_dimmer()` starts with a fresh binding.
A module-level variable would instead be shared by both dimmers.

## Your edit

Change `make_log` in `log.mjs`. Keep its named export and the shape of
each returned entry. The first entry in a new log gets serial 1. Advance
that log's serial by one on every call, even for a repeated target.
Two calls to `make_log("East")` must produce independent logs.

Run `./orrery js-ts check 06`. In the demo, look for the
sequence 1, 1, 2, 2. Which variable belongs to a log and which parameter
changes for every entry?
