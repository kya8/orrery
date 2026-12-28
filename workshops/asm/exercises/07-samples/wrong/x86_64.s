.intel_syntax noprefix
.text
observe:
    movzx eax, word ptr [rdi + rsi]
    ret
