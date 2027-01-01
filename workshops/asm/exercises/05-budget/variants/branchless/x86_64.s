.intel_syntax noprefix
.text
observe:
    mov eax, 0
    cmp rdi, rsi
    setbe al
    ret
