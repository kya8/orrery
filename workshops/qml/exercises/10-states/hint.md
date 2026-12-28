# 10 · Hints

1. Replace the constant state string with a ternary binding. The text at the
   bottom already responds to the same flag.
2. Coordinates grow downward. The roof's lower edge is at
   `roof.y + roof.height`. Solve for y when the lower edge should be at zero.
3. The animation uses a string naming the changing numeric property. Use the
   coordinate's name alone, without the item's ID.
