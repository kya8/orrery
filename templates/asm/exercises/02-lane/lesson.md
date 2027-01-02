# Predict the sorting lane

The sorter has four lanes numbered 0 through 3. A parcel number
arrives in RDI. The routine copies it into RAX and uses a bit mask
to choose the lane.

```asm
mov rax, rdi
and rax, 3
ret
```

Each output bit of `and` is 1 only if both input bits are 1.
The mask 3 is binary `0011`. The caller reads RAX after `ret`.

## Task

Predict the lanes for parcels 6, 10, 11 and 12. Run the sorter.
Which parcels share a lane? Why does the lane change after 11?

```sh
./orrery {{workshop}} run {{id}}
```

Once you can explain both observations, press **Enter** or run

```sh
./orrery {{workshop}} complete {{id}}
```
