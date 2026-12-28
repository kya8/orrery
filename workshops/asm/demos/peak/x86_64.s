.intel_syntax noprefix
.text
observe:
    xor eax, eax
    test rsi, rsi
    jz .Ldone
.Lsample:
    movzx ecx, byte ptr [rdi]
    cmp ecx, eax
    cmova eax, ecx
    inc rdi
    dec rsi
    jnz .Lsample
.Ldone:
    ret
