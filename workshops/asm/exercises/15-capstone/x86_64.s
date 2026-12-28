.intel_syntax noprefix
.text
observe:
    xor eax, eax
    test rsi, rsi
    jz .Ldone
.Lrecord:
    movzx ecx, byte ptr [rdi]
    # TODO Skip disabled records.
    movzx r8d, byte ptr [rdi + 1]
    imul rcx, r8
    # TODO Stop before the first overrun and track remaining time.
    add rax, rcx
.Lnext:
    add rdi, 2
    dec rsi
    jnz .Lrecord
.Ldone:
    ret
