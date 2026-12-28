.intel_syntax noprefix
.text
observe:
    mov rax, rdi
    cmp rdi, rsi
    jbe .done
    mov rax, rsi
.done:
    ret
