# JavaScript and TypeScript for C++ programmers

[Course map](../README.md#course-map) ·
[Running and diagnosing lessons](tooling.md)

The weather station reports a temperature of zero. The dashboard shows
“offline” and an archived reading changes when you adjust the sensor.
Follow the data through a few small examples to see how both bugs arise.

## Find the code that runs

Start with [lesson 01](../exercises/01-budget/lesson.md). Open
[run.mjs](../exercises/01-budget/run.mjs) and follow its import. The
relative path starts at the file doing the importing. The imported module
has its own scope and makes a function available by name with `export`.
The runtime loads the module and executes its top-level code.

The host matters. Node.js and Bun can run the console examples. A browser
provides the document, controls and input events for
[the live meter](../exercises/05-view/lesson.md). Arithmetic and object
access work the same way in all three. A call to `document.getElementById`
depends on the browser or a substitute supplied by a test.

## Predict what a copy will share

Suppose a C++ record contains its sensor by value.

```cpp
struct Sensor { int offset; };
struct Reading { int raw; Sensor sensor; };

int archived_offset() {
    Reading live{5, {1}};
    auto saved = live;
    live.sensor.offset = 3;
    return saved.sensor.offset;
}
```

The saved sensor still has offset 1. Now try a JavaScript object with
the same fields. Predict the two values printed here.

```js
const live = { raw: 5, sensor: { offset: 1 } };
const saved = { ...live };
live.raw = 9;
live.sensor.offset = 3;
console.log(saved.raw, saved.sensor.offset);
```

You get 5 and 3. Spread creates a fresh outer object. The number was
copied, and so was the reference to the nested sensor. Both records
still reach the same sensor. Test the distinction with
`saved === live` and `saved.sensor === live.sensor`. For objects, strict
equality checks identity.

`const` prevents rebinding the variable. Object properties can still
change. If the archive only needs the corrected temperature, recording
the number `live.raw + live.sensor.offset` at capture time also makes
the intended lifetime clear. Think about what must remain independent
when you [copy a target list](../exercises/02-targets/lesson.md).

## Preserve zero across an input boundary

A field read from an HTML control can be text. A parsed JSON number is
already numeric. A missing property usually gives you `undefined`.

```js
console.log("5" + 1, 5 + 1);
console.log(0 || "offline", 0 ?? "offline");
console.log(null ?? "offline");
```

The first line prints `51` and `6`. With a string operand, `+` can
concatenate. The second prints `offline` and `0`. The operator `||` uses
its fallback for any falsy value, including zero. The operator `??`
uses its fallback only for `null` or `undefined`. The third line shows
one of those cases. Decide which values mean “missing” before choosing
an operator.

JavaScript's `number` uses double precision. Division can produce a
fraction even for integer inputs. For an integer ID, check
`Number.isSafeInteger` before relying on exact arithmetic. A C++
`uint64_t` can exceed that range. If a camera sends a large ID as
decimal text, keeping that text intact avoids losing digits.

## Give the compiler evidence

TypeScript checks how values flow through your program. The workshop's
`.mts` modules use type syntax that can be erased before execution.
The runtime still has to decide whether a sensor sent a valid reading.

```ts
type Weather =
    | { kind: "online"; celsius: number }
    | { kind: "offline" };

function decode(value: unknown): Weather {
    if (typeof value === "number" && Number.isFinite(value)) {
        return { kind: "online", celsius: value };
    }
    return { kind: "offline" };
}

const input: unknown = JSON.parse("0");
const weather = decode(input);
if (weather.kind === "online") {
    console.log(weather.celsius);
}
```

The `typeof` check narrows `unknown` to a number. The finite check then
rules out infinities and `NaN`. The caller can read `celsius` inside the
online branch because the tag identifies the matching alternative, much
like selecting one type from a C++ `std::variant`.

Change the JSON source to `'"0"'` and predict which branch runs. A type
assertion such as `input as number` would leave the original string in
place. Compare [reading unknown data](../exercises/04-plan/lesson.md)
with [handling every state](../exercises/09-states/lesson.md).

## Keep the caller's type

An archive reader can take the last sample without knowing its shape.

```ts
function latest<T>(log: readonly T[]): T | undefined {
    return log.at(-1);
}

const sample = latest([{ celsius: 0, station: "West" }]);
console.log(sample?.station ?? "empty");
```

TypeScript infers both fields of the element type. An empty array has
no last element, so the return type includes `undefined`. The optional
chain `?.` skips the property read if the sample is absent. Try
`latest<number>([])` and inspect the result type.

This resembles a function template. All instantiations share the same
JavaScript body. A constraint such as `T extends { station: string }`
would let the body use the station name and still preserve extra fields
for the caller. Explore
[structural typing](../exercises/07-structure/lesson.md) and
[generic functions](../exercises/08-generics/lesson.md) together.

## Follow a change across an await

An async function starts running immediately. It returns a promise
representing eventual success or failure. Predict which offset the
archive will use in this JavaScript module.

```js
let offset = 1;
async function record(raw) {
    const at_capture = offset;
    await Promise.resolve();
    console.log(raw + at_capture, raw + offset);
}

const pending = record(5);
offset = 3;
console.log("adjusted");
await pending;
```

The console prints `adjusted` before `6 8`. Even an already fulfilled
promise makes `await` suspend the function. Its continuation runs as a
microtask after the current synchronous work. The local number remembers
the old offset. The function also closes over the outer binding, so
reading it after suspension sees the change. No second thread is needed.

If a promise rejects, `await` throws at that point. A surrounding
`try` and `catch` can handle the failure. Use `finally` for cleanup that
must run on either path. A garbage collector can reclaim an unreachable
object, but it gives you no C++ scope-exit guarantee for closing a device.

Run `./orrery js-ts demo pulses`. Mark the last synchronous line before
looking at [the demo](../demos/pulses/pulses.mjs). Which callbacks run
between the two pulses? Carry that question into
[the shutter](../exercises/03-events/lesson.md) and
[the night shift](../exercises/11-capstone/lesson.md).
