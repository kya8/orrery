.intel_syntax noprefix
.text
observe:
    cmp rdi, rsi
    jae .over
    mov eax, 1
    ret
.over:
    mov eax, 0
    ret
