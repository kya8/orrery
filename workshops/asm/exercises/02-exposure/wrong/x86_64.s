.intel_syntax noprefix
.text
observe:
    mov rax, rsi
    add rax, rdx
    imul rax, rdi
    ret
