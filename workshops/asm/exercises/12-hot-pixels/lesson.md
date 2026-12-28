# 12 · Count hot pixels

Run `./orrery asm run 12`. In the first row of detector readings, only
240 and 221 reach the threshold of 200. Why does the counter show four?

## Loading a byte and advancing the pointer

An x86 loop might use `movzx eax, byte ptr [rdi]` and then increment
`rdi`. AArch64 can do both in a single **post-indexed load**.

```asm
ldrb w7, [x6], #1
cmp w7, #128
b.lo .Lfaint
```

`ldrb` reads the byte at the current address and fills the rest of
`w7` with zeros. Only then does the processor add one to `x6`.
The comparison sets flags. Like `jb` on x86, `b.lo` branches when the
first unsigned value is smaller than the second. Equality falls through.

Follow the starter's loop in `aarch64.s`. The initial `cbz` branches
if the count is zero. At the bottom, `subs` decrements the count and
sets fresh flags. The following `b.ne` loops while that result is
nonzero. Which flags will the loop use after you add a pixel comparison?

## Your edit

`x0` points to a read-only row of unsigned bytes. Examine only the
first `x1` bytes. A pixel is hot if its value reaches or exceeds the
threshold in `x2`, which is between 0 and 255 inclusive.

Use the pixel in `w4` to decide whether to increment `x3`. Every pixel
must still advance the pointer and consume one count. Return the
number of hot pixels in `x0`, including zero for an empty row.

Run `./orrery asm check 12`. Then use `./orrery asm run 12` to see what
happens when a pixel lands exactly on the threshold.
