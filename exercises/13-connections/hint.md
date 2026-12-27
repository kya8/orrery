# 13 · Hints

1. The early return covers rejected requests. Put all success logic after it.
   Use the existing `sequence_` field and the local `name`.
2. Increment before emitting. The syntax mirrors `emit rejected(...);` with
   two arguments. The QML handler needs only two assignments. Avoid counting
   in QML because the camera already supplies the correct number.
