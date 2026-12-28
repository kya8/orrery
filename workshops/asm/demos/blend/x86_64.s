.intel_syntax noprefix
.text
observe:
    lea rax, [rdi + rsi]
    shr rax, 1
    ret
