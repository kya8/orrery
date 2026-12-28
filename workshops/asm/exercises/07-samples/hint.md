## 07 · Hints

1. The first reading should be 52 + 18 × 256. Check the load width.
2. The current address already skips two bytes per index. Keep the scale.
3. Select `word ptr` and keep `movzx` so values above 32767 stay positive.
