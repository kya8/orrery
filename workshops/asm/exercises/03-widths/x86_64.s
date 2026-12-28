.intel_syntax noprefix
.text
observe:
    # TODO Keep a 32-bit record and replace its low byte.
    mov rax, rdi
    ret
