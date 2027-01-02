# Tracing and debugging assembly

[Course map](../README.md#course-map) · [Assembly for C++](asm-for-cpp.md)

Imagine a camera reports a total brightness of 1 for the row `[1, 2]`.
Did the processor load the wrong byte, add it incorrectly or stop too
early? A trace can distinguish these explanations in a handful of steps.

Follow the [setup guide](../README.md#set-up-the-assembler-and-emulator)
and run commands from the repository root.

## Get a listing you can annotate

Open [lesson 08](../exercises/08-sum/lesson.md). You can follow along
with the [original starter](../exercises/08-sum/x86_64.s) if you have
already changed your copy.

```sh
./orrery asm --plain show 08
./orrery asm lint 08
```

LLVM assembles your source into an object file. The runner extracts
the code in `.text`. Capstone decodes those bytes at the address where
the emulator will place them. This step works without running the code.

Here is the starter listing with the columns brought closer together.
Read each line as an address, the bytes there and one instruction.

```text
0x10000  b8 00 00 00 00  mov eax, 0
0x10005  b9 00 00 00 00  mov ecx, 0
0x1000a  48 39 f1        cmp rcx, rsi
0x1000d  73 07           jae 0x10016
0x1000f  0f b6 14 0f     movzx edx, byte ptr [rdi + rcx]
0x10013  48 01 d0        add rax, rdx
0x10016  c3              ret
```

Where did `.Ldone` go? The assembler replaced the label reference with
a displacement. In `73 07`, the second byte tells the CPU to skip seven
bytes from the address of the **next** instruction. Count four bytes
for the load and three for the addition. That lands on `ret`.

Try the calculation again after your next edit. The destination address
may change even if the label stays attached to the same instruction.
Refresh the listing whenever you are matching addresses to source.

## Predict the next address

```sh
./orrery asm run 08
```

The first call supplies a pointer to `[1, 2]` in `rdi` and a count of
2 in `rsi`. The runner fills unused registers with distinct nonzero
values. Watch which instructions establish a starting value for each
register the function reads.

The trace lists executed instructions in order. The right side shows
integer registers that changed, in hexadecimal. For x86 `cmp`, `test`,
`sub` and `dec`, it also shows four flags. A blank right side still
means the instruction ran. To see where a jump went, read the address
on the next line.

1. At `0x1000a`, the comparison subtracts 2 from 0 for the flags.
   Expect `CF=1 ZF=0 SF=1 OF=0`. The unsigned comparison needed a borrow.
2. At `0x1000d`, `jae` would jump with CF clear. The next address is
   `0x1000f`, so the processor read a pixel. Look for `rdx=0x1`.
3. At `0x10013`, check for `rax=0x1`. The next address is `0x10016`.
   How many times did the load appear before the return?

Now predict the path for an empty row. With both comparison operands
zero, CF clears and ZF sets. Which two instructions will be skipped?

Orrery traces up to 24 instructions of the first call. An ellipsis means
the trace was shortened. The emulator continues running the function.
Each subsequent call starts fresh and prints its own result.

## Turn one observation into a check

```sh
./orrery asm check 08
```

The checker stops at the first mismatch. For the starter, find the
call with `pixels=[1, 2], count=2`. The expected result is `sum=3`,
but the actual result is `sum=1`. Which reading did the trace miss?
Use `./orrery asm check 08 --json` to inspect the diagnostic fields.

Read the [example calls](../exercises/08-sum/cases.json) to understand
what each one isolates. For `[255, 2, 255]`, the expected sum is 512.
What would a sum kept in just eight bits report? For `[17, 3, 4, 99]`,
the count is 2. Which bytes are accessible but outside the requested row?

Pick one prediction and make one change. The editor command opens your
copy under `local/workshops/asm/exercises/08-sum/`.

```sh
./orrery asm edit 08
./orrery asm run 08
./orrery asm check 08
```

If the failing case changes, ask which assumption the new case tests.
For a nudge, run `./orrery asm --plain hint 08`.

## Follow a working loop

Run `./orrery asm demo peak` or press **m** in the workshop. Keep
the [source](../demos/peak/x86_64.s) beside the trace. The assembler
accepts `jnz` and `jne` for the same instruction. Both jump when ZF is 0.

Find the pass that reads 90 after a peak of 224. The comparison sets
CF because 90 is below 224. The conditional move `cmova eax, ecx` runs
but leaves the peak alone. Can you find that line by its blank right
side? Which two earlier passes did change `rax`?

Now find the last `dec rsi`. The count reaches zero. This instruction
sets ZF and leaves CF untouched, so you can see both flags set at once.
The loop branch reads the ZF produced by the decrement. When tracking
a flag, work backward to the last instruction that **writes that flag**.

## Inspect the other output

In [lesson 09](../exercises/09-clamp/lesson.md), the function returns
a count and changes the caller's memory. Run `./orrery asm run 09`.
The starter reports one changed pixel on the first call. Compare
the final `bytes` with the expected `[5, 42, 42]`.

The register trace alone cannot tell you whether a store succeeded.
A store can leave every register untouched. Find the destination of
each `mov` in `./orrery asm lint 09`. Which ones write to a register?
Which ones write through a pointer?

The runner puts the last input byte just before address `0x30000`.
For three bytes, the first address is `0x2fffd`. A four-byte read
there would cross the boundary even if you only use the lowest byte.
An empty input provides no readable bytes. Inputs are read-only unless
the case specifies the expected contents after a write.

## Walk through a nested call

Use `./orrery asm lint 10` and `./orrery asm run 10` with the
[starter](../exercises/10-stack/x86_64.s). Trace two things separately.

- Follow the instruction addresses. The call at `0x1000a` saves
  `0x1000f` and transfers control to `0x10018`. The first `ret`
  resumes at the multiply. The second returns to Orrery.
- Follow `rsp`. It starts at `0x3fff8` with the outer return address
  already on the stack. Immediately before the call it is `0x3fff0`,
  a multiple of 16. The call pushes eight bytes, leaving `0x3ffe8`.
  What should each return do to the stack pointer?

Try a third pass tracking the frame count. Find the first instruction
where the value needed by the multiply is lost. Which part of the
calling convention lets the helper overwrite that register?

## When a trace is missing

A fault can stop execution before the runner prints a trace. Keep the
failing input in view and return to the listing.

- If LLVM reports a source location, check the operand sizes and the
  assembly syntax at that line. Keep `observe` at the start of `.text`.
  An unresolved address often means a misspelled local label. There is
  no linker to supply external functions.
- For a read or write fault, find the address after `At` in the listing.
  It identifies the instruction that tried the access. Reconstruct the
  data address separately from the pointer and index. Include the width
  of the access when checking the range.
- If the instruction limit expires, circle every backward branch.
  What changes on each trip, and what eventually ends the loop? Check
  that each exit reaches a return. Each call gets up to 4096 instructions.
- If the runner asks you to restore a register, compare its value at
  entry with its value on **every** exit, including early returns.
  Check the stack pointer too. The caller needs its original stack
  position and all preserved integer registers back.

For another experiment, run `./orrery asm demo blend`. Compare the
three traces with [Assembly for a C++ programmer](asm-for-cpp.md).
Which register changes from `0x12d` to `0x96` on each processor?
