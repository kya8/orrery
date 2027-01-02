# Follow a JavaScript import

An ECMAScript module gives a file its own scope. An `export` makes a
name available to another module. Try two files in the same directory.

In `units.mjs`, define a conversion.

```js
export function minutes(hours) {
    return hours * 60;
}
```

In `report.mjs`, import the function by name.

```js
import { minutes } from "./units.mjs";
console.log(minutes(1.5));
```

Predict the result. Run `node report.mjs` or `bun run report.mjs` in
that directory. Both should print `90`.

Now remove `export` and run again. The file still exists, but the
import requests a name the module no longer offers. Restore the export
and try changing the number of hours.
