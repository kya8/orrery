# Brightest pixel

Run `./orrery asm demo peak`. The first three readings are 17, 224
and 90. Watch RAX in the [x86-64 loop](x86_64.s). Why does the third
`cmova` leave the result unchanged?

The loop loads one unsigned byte into ECX, compares it with the maximum
in EAX and copies it only if it is above that maximum. After `cmp`,
`cmova` copies when both CF and ZF are clear. The loop still branches
to visit the next pixel.

Try following the second call on paper. The brightest byte is outside
the requested count. Which instruction prevents a third load?

[Back to the workshop](../../README.md)
