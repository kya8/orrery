.intel_syntax noprefix
.text
observe:
    # TODO Load the whole sample.
    movzx eax, byte ptr [rdi + rsi*2]
    ret
