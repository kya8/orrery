# Save the morning temperature

A station updates its display at noon. Will the morning log change too?

A JavaScript variable can refer to an object. Assigning the object
to another variable gives you a second way to reach it. Spreading its
fields into a new object with `{ ...station }` makes a shallow copy.

```js
const station = { degrees: 6 };
const live = station;
const morning = { ...station };
station.degrees = 9;
```

## Task

Predict `live.degrees` and `morning.degrees`. Run the example and
explain which variable still refers to the station's own object.

```sh
./orrery {{workshop}} run {{id}}
```

When you can explain both readings, press **Enter** or run

```sh
./orrery {{workshop}} complete {{id}}
```
