.intel_syntax noprefix
.text
observe:
    mov eax, 0
    mov ecx, 0
.Lnext:
    cmp rcx, rsi
    jae .Ldone
    movzx edx, byte ptr [rdi + rcx]
    add rax, rdx
    inc rcx
    jmp .Lnext
.Ldone:
    ret
