.intel_syntax noprefix
.text
observe:
    mov eax, 0
    cmp rsi, 0
    je .Ldone
.Lpixel:
    mov cl, byte ptr [rdi]
    cmp cl, dl
    jbe .Ladvance
    # TODO Replace the bright pixel in the row.
    mov cl, dl
    inc rax
.Ladvance:
    inc rdi
    dec rsi
    jne .Lpixel
.Ldone:
    ret
