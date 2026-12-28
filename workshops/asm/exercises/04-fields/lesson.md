# 04 · Decode a channel

The radio packs several fields into one telemetry word. Run
`./orrery asm run 04`. Why should `0x0357` and `0xa357` both report
channel 3?

## Move a field, then isolate it

Number the bits from zero at the right. The radio stores a sample in
bits 0–7, a channel in bits 8–11 and flags above them. The channel fills
one hex digit. In `0xa357`, the sample is `0x57` and the flags are `0xa`.

Consider a different problem. To read bits 4–7 from RAX, use

```asm
shr rax, 4
and rax, 0xf
```

`shr` shifts right, discards bits that fall off the low end and fills
the high end with zeros. `and` keeps a bit only where both operands
have a one. The mask `0xf` is four ones in binary. Try the example on
`0xa357`. The shift gives `0xa35` and the mask leaves 5.

## Your edit

In `x86_64.s`, extract the unsigned channel from the word in RDI. The
starter copies it into RAX. Move bit 8 down to bit 0 and keep exactly
four bits. Return the channel number, from 0 through 15.

Run `./orrery asm check 04`. Compare the first two calls. Which one
would also work if you left out the mask?
