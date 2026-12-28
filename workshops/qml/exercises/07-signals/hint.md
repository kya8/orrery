# 07 · Hints

1. The tap handler is nested inside the shutter. Qualify both the signal and
   the property with the root ID, `shutter`.
2. The receiving function already names the payload `count`. Use it even if the
   slider currently shows another number.
3. In JavaScript, `sum += value` works as in C++. The total belongs to `panel`.
