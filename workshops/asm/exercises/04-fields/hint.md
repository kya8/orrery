## 04 · Hints

1. Count the bits below the field to find the shift distance. Count the
   bits inside the field to find the width of the mask.
2. Shifting right by eight discards the sample. The high flags still sit
   above the channel in the shifted value.
3. Put `shr rax, 8` before `and rax, 0xf`. The mask keeps the low four
   bits of the shifted word.
