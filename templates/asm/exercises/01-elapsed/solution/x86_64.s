.intel_syntax noprefix
.text
observe:
    mov rax, rsi
    sub rax, rdi
    ret
