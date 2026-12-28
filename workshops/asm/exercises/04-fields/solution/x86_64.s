.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    shr rax, 8
    and rax, 15
    ret
