.intel_syntax noprefix
.text
observe:
    # TODO Keep the frame count safe across the call.
    sub rsp, 8
    mov rcx, rdi
    mov rdi, rsi
    call .Lhelper
    imul rax, rcx
    add rsp, 8
    ret

.Lhelper:
    mov ecx, 2
    mov rax, rdi
    add rax, rcx
    ret
