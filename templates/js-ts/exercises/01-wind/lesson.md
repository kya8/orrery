# Report the wind speed

The last wind speed was 12 km/h. Should the display show the same
value when the sensor goes silent and when the air is calm?

TypeScript's `number | null` allows a number or a missing reading.
The operator `??` chooses a fallback for `null` or `undefined`.
For example, `label ?? "unknown"` keeps even an empty string.
The operator `||` also replaces empty strings and zero.

## Task

Edit `wind.mts`. Return the current speed whenever the sensor reports
a number. If it sends `null`, return the previous speed.

Compare the three readings before and after your change.

```sh
./orrery {{workshop}} run {{id}}
./orrery {{workshop}} check {{id}}
```
