.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    # TODO Extract bits 8 through 11 from the telemetry word.
    ret
