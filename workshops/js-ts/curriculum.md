# Designing the JavaScript and TypeScript workshop

The learner can follow C++ functions, records and callbacks. Start with
one question about the observatory. If the display looks right on the
first frame, what evidence would show it keeps working on the next?

Move from values and identity to work that finishes later. A camera
message then gives the learner a reason to check types at runtime before
studying the compiler in depth. The scheduler brings those decisions
together. Its public report, exposure log and behavior on failure should
all agree.

Each exercise supplies its own data. Use [Pulses](demos/pulses/README.md)
to discuss ordering and [Night shift](demos/night-shift/README.md) to
contrast a display budget with a hard deadline. Neither demo is required
to pass a lesson.

When changing a check, try it with both Node and Bun. Preserve the same
observable behavior even if the runtimes print different diagnostics.
After a TypeScript upgrade, revisit expected errors in the type examples
as well as the diagnostic strings in the manifest.

## budget

Implement a calculation behind a plausible fixed reading. Vary the two
inputs independently and include a plan beyond the limit. In the last
case the clock must continue counting while the meter stays full. That
distinction will matter again when the display becomes interactive.
Keep the hand-picked examples first for clear feedback. A second pass
varies both inputs with a fixed seed and reports the failing plan.

## targets

Repair a queue that shares data with the catalog. Filtering at the exact
altitude threshold checks selection. Editing fields in each list after
selection exposes a shared record even when the arrays are distinct.
Keep the records flat unless the lesson also teaches nested copies.

## events

Repair the lifetime of an asynchronous camera session. Ask when the
caller can safely announce completion. A short log reveals an early
return. A full log with two opens in a row reveals overlapping work.
Keep the simulated close on a later turn so both errors remain visible
without relying on the speed of the machine.

## plan

Implement the boundary between an unknown camera message and a usable
plan. Pair valid numbers with lookalike strings, then try missing fields,
unsafe integers and extra metadata. A type assertion can compile while
leaving the wrong value intact, so the runtime checks carry the evidence
here. Save malformed JSON syntax for a separate parsing exercise.

## view

Extend a working initial draw to handle input. Move each slider in turn,
cross the budget and move back. A listener on just one control fails
partway through that sequence. The test supplies a small DOM substitute.
Use the browser to assess dragging, keyboard input and the visible meter.

## closures

Implement a log factory. Alternate calls to two logs and then open
another with an existing station name. The serials distinguish per-call,
per-station and per-log state. Revisit the saved first entry after later
calls to check that the log has kept a history.

## structure

Repair a type that rejects a usable handwritten note. The example
already prints both labels. Have the learner locate the compiler's
objection in the caller and trace it to the parameter declaration.
Keep invalid calls in `types.mts` so making every field optional cannot
silently pass the lesson.

## generics

Generalize a numeric selector to preserve the caller's item type. The
type examples check inference for strings and records and require the
caller to handle an empty result. Tied records check object identity.
An all-negative set separates the initial ranking assumption from the
type change.

## states

Complete a formatter for a tagged union. Each branch should have just
the data it needs. Check the exact label for fault code zero to catch a
truthiness shortcut. As a follow-up, temporarily add a new alternative
and ask where the compiler flags it. This probes exhaustiveness beyond
the current examples.

## tooling

Configure test scripts in a package whose previews already work. Ask the
learner to identify the runtime and the tests that ran from the output.
The checker inspects both command lines and executes the observation
tests with the selected runtime. Keep those tests separate from the
workshop check so neither command can recursively launch the other.

## capstone

Implement the scheduler with a camera supplied by the caller. Freeze the
jobs and record opens and closes to assess order without real delays.
Pair an exact fit with a pause inside a job where a later frame would fit.
An empty queue and a nonempty queue with zero time need different reports.
Finally, inject a camera failure and count calls to detect a retry or a
silently skipped frame.

## event-order

Revisit the scheduler with a prediction exercise. Ask learners to trace
two functions through an already fulfilled promise. They should explain
why a report can precede the close even with an instant camera. The check
keeps both traces reproducible. Learners assess their own explanations
against the output before confirming completion.
