.text
observe:
    mov x3, #0
    cbz x1, .Ldone
.Lpixel:
    ldrb w4, [x0], #1
    // TODO Skip the increment when this pixel is too dim.
    add x3, x3, #1
.Lnext:
    subs x1, x1, #1
    b.ne .Lpixel
.Ldone:
    mov x0, x3
    ret
