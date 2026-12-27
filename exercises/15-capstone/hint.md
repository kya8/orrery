# 15 · Hints

1. Guard `jobs_.empty()` before accessing `front()`. Copy the name using
   `const auto`, since a reference into a removed job would dangle.
2. For an edit, get `const auto first = index(0, 0);`. After decrementing
   the count, use `emit dataChanged(first, first, {FramesRole});`.
3. For removal, bracket `jobs_.pop_front()` with `beginRemoveRows({}, 0, 0)`
   and `endRemoveRows()`. The two final signals are common to both branches.
4. In the handler assign `name` to `root.lastTarget`. In the Timer combine
   `root.automatic` and `root.remaining > 0` with logical AND.
