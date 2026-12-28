.intel_syntax noprefix
.text
observe:
    movzx eax, word ptr [rdi + rsi*2]
    ret
