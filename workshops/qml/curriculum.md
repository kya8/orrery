# Designing the QML and Qt workshop

Start with a C++ programmer who can read a lambda and a container but
has never built a Qt application. The first console programs make the
build system and event loop visible. Move into Qt Quick once the learner
can explain how a resource reaches the executable and when a callback
runs. Return to C++ when several views need the same state.

The recurring question is who owns a value and how the next observer
learns of a change. The final queue gives three different answers for
one camera action. The row, the total and the last capture each need a
different kind of update.

Use [Lunar Observatory](demos/observatory/README.md) to trace a complete
interaction before teaching the pieces. Revisit
[Binding bench](demos/bindings/README.md) after the first live bindings
and again when their inputs come from C++.

Keep each preview independent. When changing the artwork, preserve the
object names used by the checks or update both together. Use changed
inputs, signal arguments and geometry as evidence. A screenshot alone
can hide a broken binding. Recheck the lint diagnostics when updating Qt.

## kit

Configure one resource in a console executable. A successful build can
still leave the station unable to identify itself. The executable checks
the contents at the resource path. Launch it from another directory to
distinguish embedded data from a file found by accident.

## events

Connect a beacon to a receiver on the same thread. A marker records
when both sends have returned. Its position relative to the two pulses
distinguishes immediate delivery from queued delivery. The printed log
also distinguishes a missing connection from a timing error.

## tools

Repair property lookups in a compiled module that appears to work.
Keep the lint check and the launch check together. The first detects
implicit ownership. The second changes station status and observes the
display so a fixed string cannot satisfy both goals.

## objects

Repair a finder using the visual parent as the frame of reference.
Check the initial planet settings, then vary magnification and window
size independently. The center should stay put even when the planet's
top left corner moves.

## bindings

Implement the duration and the width of a budget meter. Change each
input and the available width separately. An overrun should fill the
track while the clock keeps counting. Ask which dependencies explain
why resizing changes only the width.

## components

Extend a preset card with required inputs. Create a card without each
input in turn, then create two complete cards and update just one.
Testing outside the original row exposes dependencies on the caller's
object tree and checks that live values belong to each instance.

## signals

Repair both ends of a shutter event. Count emissions and inspect each
burst size after a click. Send a separate pair of events directly to
the receiver to distinguish an incorrect running total from a bad
payload. Two equal bursts should still be two events.

## layouts

Repair the sky and details row. Resize it with the second panel both
visible and hidden. Account for the spacing only when both panels are
present. Let Qt finish its layout pass before inspecting the dimensions
so the check measures the new geometry.

## delegates

Implement row labels and tap selection against a small QML model.
Change a duration, then insert a record above it. Locate the same target
at its new position and tap it. This exposes a cached index even if the
initial labels were correct.

## states

Implement both directions of a roof transition. Inspect the state and
position immediately after a tap, then wait for the destination. Resize
while open before closing. Allow for variation in frame timing while
still distinguishing motion from an instantaneous jump.

## properties

Repair a setter whose private value can diverge from the displayed
total. Observe the total and count notifications separately. Include
two different inputs that clamp to the same effective value. This tests
both when to notify and what an observer can read during delivery.

## methods

Extend a C++ planner and call it from QML. Check partial frames and
nonpositive inputs directly before testing whether the label method is
visible. Change both the name and duration to expose a caption that was
computed only once. Preserve the Unicode example across the boundary.

## connections

Complete a capture request from QML through C++ and back. Put an invalid
name between two accepted requests. The rejection should change the
message without consuming a frame number. Compare the C++ signal
arguments with the resulting display to locate a failure on either side.

## model

Implement a duration role and append validated targets to a C++ list
model. Read two different durations through real delegates. Check the
announced insertion range as well as the new row. Invalid input must
leave both the row count and the signal count unchanged.

## capstone

Advance a queue with several frames for one target and a single frame
for the next. Compare the notifications for editing a row and removing
it. Each step should also update the total and identify the target that
just finished a frame. Try another step after the queue empties.

For automatic capture, enable the timer mode while idle, add a job,
pause and resume. Observe the final empty queue and stopped timer.
Keep the manual path independently testable so a timer failure cannot
hide a broken model update.
