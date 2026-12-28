# 09 · Hints

1. Match the exact role names in `ListElement`. The view supplies `index`
   separately.
2. Declare those inputs on the delegate with `id: row`. Refer to them in its
   children as `row.targetName`, `row.minutes` and `row.index`.
3. In JavaScript, adding a string to a number produces text. Preserve the
   leading space in `" min"`.
