# 15 · Build a capture queue

Queue two targets with `./orrery qml run 15`. Each dot is one frame. Finish the
simulator so **Step** takes a single frame and **Auto** drains the queue.

## Decide who owns what

C++ owns a `std::deque<Job>` and exposes rows through `QAbstractListModel`.
The read-only `framesLeft` property sums the jobs on demand. QML owns the
controls, timer and most recent target label. An event-loop timer schedules
small operations without blocking input. Its interval can slip when the UI
thread is busy. Never sleep on that thread to simulate an exposure.

Three observers need different information. A delegate watches a role of
one row. The heading observes a property over the entire queue. The footer
remembers each capture event. Updating just one observer leaves stale UI.

## Edit capture_queue.cpp

Implement `advance()` for a first-in, first-out queue.

1. Do nothing if empty. Otherwise copy the first target's name by value
   before changing the queue.
2. When multiple frames remain in that job, decrement its count and emit
   `dataChanged` for row zero and `FramesRole`. When only one remains,
   remove the job using the model removal protocol.
3. After either change, emit `framesLeftChanged()` once, followed by
   `frameCaptured` with the saved name.

## Edit Main.qml

In the Connections handler set `lastTarget` from the signal argument.
Bind the Timer's `running` property to automatic mode **and** a positive
remaining count. A paused or empty queue must stay idle.

Run `./orrery qml check 15`. Then queue two frames for Orion and one for Vega.
Step once, switch to Auto and wait for the queue to empty. The last name
should be Vega. Add another job while Auto is still enabled.

For an extra challenge, add **Skip target**. Which observers should it notify?
