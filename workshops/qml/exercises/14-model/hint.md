# 14 · Hints

1. Mirror the existing `NameRole` case. Validate all input before calling
   `beginInsertRows`, so an early return never leaves the model mid-update.
2. For an append the new row number equals the old `rowCount()`. Pass it as
   both ends of the insertion range. Use
   `targets_.push_back({trimmed, seconds})` between the begin and end calls.
