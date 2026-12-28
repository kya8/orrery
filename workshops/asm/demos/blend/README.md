# One blend, three CPUs

Run `./orrery asm demo blend`. Two adjacent pixels measure 200 and 101.
Predict their average if the display can only show whole numbers.

Each implementation adds two unsigned bytes in a wide register and
shifts right by one. The sum is 301 (`0x12d`). Dropping the low bit
leaves 150 (`0x96`). Why would an eight-bit sum give the wrong answer?

- [x86-64](x86_64.s) uses `lea` to compute the sum of RDI and RSI in
  RAX. Here the brackets describe arithmetic. No memory is read.
- [AArch64](aarch64.s) writes the sum into the first argument register
  X0, then uses `lsr` to divide by two.
- [RV64I](riscv64.s) also reuses its first argument, A0. The last
  letter of `srli` tells you the shift count is an immediate constant.

Compare the instruction addresses. Which encoding takes the fewest
bytes? Does the number of instructions change?

[Back to the workshop](../../README.md)
