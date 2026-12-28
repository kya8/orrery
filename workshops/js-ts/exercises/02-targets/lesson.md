# 02 · Copy a target list

Run `./orrery js-ts run 02`. The operator has changed a queued
target's frame count. Check the original catalog. Who changed that too?

## A new array can still share its elements

Copying a C++ `std::vector<Target>` normally copies each target. In
JavaScript a variable holding an object stores a reference to it. Arrays
are objects too. `const` keeps a variable bound to the same object, but
you can still edit that object's properties.

```js
const lamps = [{ name: "red", on: true }, { name: "blue", on: false }];
const lit = lamps.filter(lamp => lamp.on);
lit[0].name = "amber";
```

`filter` calls the arrow function once per element and keeps the ones
that pass. The new array's first element still refers to the red lamp.
Inspect `lamps[0].name` now and you'll find `"amber"`.

`map` builds an array from the values its callback returns. An object
literal with spread, `{ ...lamp }`, copies the lamp's own enumerable
properties into a new object. This is a shallow copy. Nested objects
would still be shared.

## Your edit

In `targets.mjs`, implement `queue_visible`. The input is an array of
plain records whose fields are strings or numbers.

1. Return a new array of targets at least 30 degrees above the horizon.
   Preserve their order and all their fields.
2. Give the queue independent records. Editing either list must leave the
   other untouched, including the original frame counts.

Run `./orrery js-ts check 02`. What happens if you do only the
first step? Try it in the demo before adding the second.
