# 11 · Hints

1. Normalize before comparing. Going from 1 to −4 requests the same physical
   exposure. Copy the result of `std::clamp` by value because the bounds are
   temporaries.
2. Return early for a no-op. Assign the member before `emit secondsChanged();`.
   A connected observer can call the getter before the signal function returns.
