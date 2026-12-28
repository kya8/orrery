## 02 · Hints

1. Start with the frame count already in RAX. Which input is charged
   once per frame and which is charged once per session?
2. Multiply RAX by the seconds in RSI. Adding the setup to those seconds
   before multiplying would charge it repeatedly.
3. Place `imul rax, rsi` and then `add rax, rdx` before `ret`.
