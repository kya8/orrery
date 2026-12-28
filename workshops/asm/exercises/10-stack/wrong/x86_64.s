.intel_syntax noprefix
.text
observe:
    sub rsp, 8
    mov rbx, rdi
    mov rdi, rsi
    call .Lhelper
    imul rax, rbx
    add rsp, 8
    ret

.Lhelper:
    mov ecx, 2
    mov rax, rdi
    add rax, rcx
    ret
