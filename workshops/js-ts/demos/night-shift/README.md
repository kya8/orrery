# Night shift

Run `./orrery js-ts demo night-shift` and open the printed URL,
or open [index.html](index.html) directly. The simulator works offline.
The sky is schematic and the budget is a soft limit.

1. The queue starts at 120 seconds. Add the suggested four frames of
   Altair. Predict which number changes when you press **Step**.
2. Reset, then add five frames at 30 seconds instead. The bar stops at
   100% while the clock shows 270 seconds. How far over budget are you?
3. Press **Auto** and watch the outlined star. Pause, remove a job and
   resume. The timer stops when the queue empties.

Trace a click through [app.js](app.js). The form copies slider values into
a new job. Each call to `step` in [session.js](session.js) moves one frame
from queued time to captured time. Their sum stays constant. Only adding,
removing or resetting jobs can change the planned duration.

Try changing the timer's delay. Why does the simulated exposure time stay
the same even though the queue finishes sooner?
