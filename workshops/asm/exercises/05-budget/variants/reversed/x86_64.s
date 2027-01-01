.intel_syntax noprefix
.text
observe:
    mov eax, 1
    cmp rsi, rdi
    jae .done
    mov eax, 0
.done:
    ret
