## 15 · Hints

1. Trace one block on paper. Keep the time spent and time left in
   separate registers. Their sum stays equal to the original budget.
2. The high bit of a byte is `0x80`. After testing it in `cl`, use
   `.Lnext` to advance both the pointer and the loop counter.
3. After the multiply, compare `rdx` with `rcx`. If the remaining
   budget is below the cost, jump to `.Ldone`. Otherwise subtract the
   cost before adding it to the total. Use an unsigned comparison.

The reference answer combines the comparison and the subtraction.
`sub` sets the same flags as `cmp`. If `jb` detects a borrow, the
function returns immediately and never uses the wrapped budget.
