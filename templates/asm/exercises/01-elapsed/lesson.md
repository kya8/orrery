# Time a parcel

A parcel enters a sorter at tick 4 and leaves at tick 10. How long
did it spend inside?

The caller puts the entry tick in RDI and the exit tick in RSI.
These registers each hold 64 bits. The starter copies RSI into RAX,
where the caller looks for the result after `ret`.

In Intel syntax the destination comes first. For example, `sub rcx, 2`
changes RCX from 9 to 7. The second operand can also be a register.

## Task

Edit `x86_64.s` to return the elapsed ticks in RAX. The exit tick
is at least the entry tick. Keep the full 64-bit result.

Compare the trace before and after your edit.

```sh
./orrery {{workshop}} run {{id}}
./orrery {{workshop}} check {{id}}
```
