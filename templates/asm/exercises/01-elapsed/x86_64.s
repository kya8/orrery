.intel_syntax noprefix
.text
observe:
    mov rax, rsi
    # Measure from the entry tick.
    ret
