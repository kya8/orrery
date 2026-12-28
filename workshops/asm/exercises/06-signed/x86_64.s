.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    # TODO Keep the colder reading, including values below zero.
    ret
