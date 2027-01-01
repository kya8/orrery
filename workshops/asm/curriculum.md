# Designing the assembly workshop

Start with a C++ programmer who can follow arithmetic, a loop and a
pointer through an array. No assembler experience is assumed. Ask the
learner to predict a register value before reading the trace, then
identify the instruction that explains the first difference.

Keep the System V AMD64 calling convention constant while introducing
registers, flags, memory and calls. Change one familiar calculation at
a time when moving to AArch64 and RV64I. Return to x86-64 for a packed
plan that combines pointer bounds, bit fields and a running budget.

Use [Brightest pixel](demos/peak/README.md) after the first loop to
compare a conditional move with a jump. Use
[One blend, three CPUs](demos/blend/README.md) to compare the cost in
instructions of the same operation across architectures.

The first case supplies the trace shown by `run`. Keep it short enough
to expose the interesting decision. When adding cases, check that the
first mismatch still diagnoses the intended error for each variant.
Compare returned values and visible memory effects. If a lesson also
requires a particular technique, inspect the disassembly or trace to
confirm it was used.

## registers

Repair a station that returns a constant. Vary the identifier, include
zero and set a bit above the low 32. A patch that repeats the first
answer will fail on the next call. Ask the learner to distinguish the
assembler directives and entry label from the instructions that run.

## exposure

Implement the elapsed time for a multi-frame exposure. Start with zero
setup to isolate multiplication. Add setup to the same plan to detect
charging it once per frame. A product of two powers of two tests where
the result wraps and what remains after the final addition.

## widths

Repair a camera tag in a record. Use a pair of inputs that differ only
above bit 31 and expect the same result. Then vary the high bits of the
camera number. The two comparisons distinguish clearing the high half
of the destination from replacing only the low byte.

## fields

Extract a channel from a packed telemetry word. Hold the channel and
sample constant while turning on the flags above them. A shift alone
can pass the first example. Include channels zero and fifteen so both
ends of the four-bit range are observable.

## budget

Implement an unsigned fit decision. Compare below, equal and above
budget, then put the high bit in each argument in turn. Have the
learner trace the branch for an exact fit and explain which flag made
the difference. Keep examples that take both paths through a conditional
jump. A branchless comparison returns the right values but skips the
technique. Reversing the operands and condition is a valid alternative.

## signed

Repair a minimum calculation with probes on either side of zero.
Swap which side is negative, then compare two negative readings.
Include the lowest signed value opposite a positive one to show why
looking only at the sign of a wrapped subtraction can fail.

## samples

Repair a load of an unsigned 16-bit sample. At index zero the two
different bytes reveal byte order and width. Moving to index one exposes
incorrect address scaling. A sample with every bit set distinguishes
zero extension from sign extension.

## sum

Extend a single load into a bounded loop. Start with two pixels, then
check an empty row and a total wider than one byte. Give the routine
more data than the requested count. A zero in the middle of a row is a
reading and must leave the remaining iterations intact.

## clamp

Repair an in-place edit. The starter can count the correct number of
changes while leaving memory untouched. Compare both the count and the
entire resulting buffer, including untouched bytes past the requested
prefix. Values around 128 make a signed byte comparison visible.

## stack

Repair a caller whose helper reuses a temporary register. Track the
frame count and the caller's original saved register independently.
Keep the actual call in the check. A correct elapsed time can coexist
with a misaligned call or a corrupted register on return.

## guide

Repair an AArch64 mount calculation. Establish which register now
carries both an input and the result. Compare a forward correction,
a reverse correction that crosses zero and a large starting position.
Ask where scaling happens in the instruction and what a narrower write
would do to the sign of the result.

## hot-pixels

Extend a loop that already advances its pointer. Include a pixel equal
to the threshold and a bright pixel just past the requested count.
Follow one dim pixel through the loop to show which operations still
run when the counter stays unchanged. Identify which comparison or
subtraction last wrote the flags before each branch.

## thermometer

Repair an RV64I conversion from eighths of a degree. Pair a negative
whole degree with one eighth below zero. These distinguish the choice
of shift from the choice of rounding rule. Change the sign of the bias
to expose an assumption that calibration always lowers the reading.

## clear-window

Find the first pair of clear minutes in a bounded forecast. Place the
only match at an odd index, then provide several matches. The learner
must consider overlapping pairs and stop at the earliest success.
Check lengths zero and one before discussing the two byte loads.

## capstone

Complete a scheduler for two-byte records. Lead with an exact fit and
then a disabled block large enough to exhaust the budget if charged.
Include a later affordable block after an overrun to distinguish stopping
from skipping. Track the pointer in bytes and the remaining length in
records. A short prefix and a large budget check those units separately.
