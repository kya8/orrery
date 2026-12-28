# 11 · Hints

1. A loop over jobs and a loop over frames let you pause halfway through a
   target. Use local counters so frozen inputs work.
2. Add the next frame's duration to the elapsed time in your comparison.
   Looking only at the time already spent lets the last exposure overrun.
3. Return from inside the inner loop when a frame won't fit. Otherwise
   `await expose(job.target, job.seconds)` and then update elapsed time.
   Only the path past both loops has finished the entire queue.
