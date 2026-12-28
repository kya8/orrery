.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    imul rax, rsi
    add rax, rdx
    ret
