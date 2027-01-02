# Read a register trace

A trace pairs each executed instruction with the registers it changed.
The emulator prints values in hexadecimal. Each digit represents four
bits, so `0x100` is 256 and `0x10` is 16.

## Find the first unexpected change

Suppose a counter starts at 256 and should rise by one. The trace shows

```text
mov rax, 0x100    rax=0x100
mov al, 1         rax=0x101
mov eax, 1        rax=0x1
```

The second instruction writes AL, the low eight bits of RAX. The rest
of the register stays intact. Writing EAX replaces the low 32 bits and
clears the high 32 bits. That last write loses the earlier count.

Try starting at `0x102` instead. The AL write still produces `0x101`.
It replaces a byte. To increase the counter, use `add rax, 1`.
