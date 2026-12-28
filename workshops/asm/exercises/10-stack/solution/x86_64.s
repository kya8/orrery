.intel_syntax noprefix
.text
observe:
    push rbx
    mov rbx, rdi
    mov rdi, rsi
    call .Lhelper
    imul rax, rbx
    pop rbx
    ret

.Lhelper:
    mov ecx, 2
    mov rax, rdi
    add rax, rcx
    ret
