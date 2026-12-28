.intel_syntax noprefix
.text
observe:
    xor eax, eax
    test rsi, rsi
    jz .Ldone
.Lrecord:
    movzx ecx, byte ptr [rdi]
    test cl, 0x80
    jnz .Lnext
    movzx r8d, byte ptr [rdi + 1]
    imul rcx, r8
    cmp rdx, rcx
    jb .Lnext
    sub rdx, rcx
    add rax, rcx
.Lnext:
    add rdi, 2
    dec rsi
    jnz .Lrecord
.Ldone:
    ret
