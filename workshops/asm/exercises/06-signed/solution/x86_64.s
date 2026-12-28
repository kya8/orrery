.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    cmp rdi, rsi
    jle .done
    mov rax, rsi
.done:
    ret
