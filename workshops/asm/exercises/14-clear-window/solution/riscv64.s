.text
observe:
    addi t0, zero, 0
.Lpair:
    addi t1, t0, 1
    bgeu t1, a1, .Lnone
    lbu t2, 0(a0)
    bgeu t2, a2, .Lnext
    lbu t2, 1(a0)
    bgeu t2, a2, .Lnext
    addi a0, t0, 0
    ret
.Lnext:
    addi t0, t0, 1
    addi a0, a0, 1
    jal zero, .Lpair
.Lnone:
    addi a0, a1, 0
    ret
