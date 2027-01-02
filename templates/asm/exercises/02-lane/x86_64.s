.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    and rax, 3
    ret
