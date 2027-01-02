# Weather station

Start with a missing measurement, then ask what happens to a stored
reading when new data arrives. Each example uses its own station data.

## wind

Compare a silent sensor with a sensor reporting calm air. A fixed
fallback can look right if the previous speed was zero. Vary the
previous speed, then report zero to expose a truthiness check.

## snapshot

Have learners trace a single field update. Two variables can refer to
one object even when both bindings are constant. A shallow copy keeps
the original number. Ask which objects exist before the update.
